/**
 *****************************************************************************************
 *
 * @file main.c
 *
 * @brief 系统主入口文件（Main function Implementation）
 *
 * 本文件是 BLE + FreeRTOS 应用程序的主入口，负责：
 *   1. 初始化外设（SPI、GPIO、RTC 等）
 *   2. 启动 BLE 协议栈
 *   3. 创建 FreeRTOS 初始化任务
 *   4. 处理硬件按键事件，触发健康传感器（GH3036）的启停
 *
 * 典型启动顺序：
 *   main() -> app_periph_init() -> ble_stack_init()
 *          -> xTaskCreate(vStartTasks) -> vTaskStartScheduler()
 *          -> vStartTasks: app_calendar_init() + app_thread_init()
 *
 *****************************************************************************************
 * @attention
  #####Copyright (c) 2019 GOODIX
  All rights reserved.

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:
  * Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
  * Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.
  * Neither the name of GOODIX nor the names of its contributors may be used
    to endorse or promote products derived from this software without
    specific prior written permission.

  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
  ARE DISCLAIMED. IN NO EVENT SHALL COPYRIGHT HOLDERS AND CONTRIBUTORS BE
  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
  POSSIBILITY OF SUCH DAMAGE.
 *****************************************************************************************
 */

/*
 * INCLUDE FILES
 *****************************************************************************************
 */
#include "user_app.h"
#include "user_periph_setup.h"
#include "gr_includes.h"
#include "scatter_common.h"
#include "flash_scatter_config.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "watcher.h"
#include "custom_config.h"
#include "patch.h"
#include "app_log.h"
#include "pmu_calibration.h"
#include "app_rtc.h"
#include "dfu_port.h"
#include "board_SK.h"

#include "app_thread.h"   /* 应用业务主线程（包含健康/IMU模块初始化与事件分发） */

/*
 * DEFINES
 *****************************************************************************************
 */
/* DFU日志存储任务栈大小，单位：word（4字节） */
#define LOG_STORE_DUMP_TASK_STACK_SIZE  ( 512 )//unit : word

/* DFU调度任务栈大小；GR5515平台内存较大，使用2K word */
#ifdef SOC_GR5515
#define DFU_TASK_STACK_SIZE             ( 1024 * 2 )//unit : word
#else
#define DFU_TASK_STACK_SIZE             ( 256 )//unit : word
#endif

/*
 * LOCAL VARIABLE DEFINITIONS
 *****************************************************************************************
 */
/**@brief BLE协议栈堆内存初始化（通过宏展开为静态数组） */
STACK_HEAP_INIT(heaps_table);

/** RTC日历时间全局变量，用于传感器时间戳基准 */
calendar_time_t g_calendar_time;

/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */
/** DFU运行信号量：DFU开始时释放，驱动dfu_schedule_task执行调度 */
static SemaphoreHandle_t dfu_running_semaphore = NULL;
/** DFU中断信号量：DFU结束/中止时释放，退出调度内层循环 */
static SemaphoreHandle_t dfu_break_semaphore = NULL;

/**
 * @brief DFU状态设置接口（由BLE OTA服务回调调用）
 * @param status 0x01: DFU开始运行; 0x02: DFU中止/完成
 *
 * 通过信号量通知 dfu_schedule_task 进入或退出 DFU 调度循环。
 */
void dfu_status_set(uint8_t status)
{
    if (status == 0x01) {
        /* DFU开始：释放running信号量，使dfu_schedule_task开始执行 */
        if (dfu_running_semaphore != NULL) {
            xSemaphoreGive(dfu_running_semaphore);
        }
    } else if (status == 0x02) {
        /* DFU完成或中止：释放break信号量，退出dfu调度内层循环 */
        if (dfu_break_semaphore != NULL) {
            xSemaphoreGive(dfu_break_semaphore);
        }
    }
}

/**
 * @brief DFU调度任务
 *
 * 等待 dfu_running_semaphore 信号量，进入 DFU 固件更新调度循环。
 * 每隔 10ms 调用一次 dfu_schedule()，直到收到 dfu_break_semaphore 才退出。
 * 此任务优先级为 configMAX_PRIORITIES - 2（高优先级），保证OTA不被抢占。
 *
 * @param p_arg 未使用
 */
static void dfu_schedule_task(void *p_arg)
{
    if (dfu_running_semaphore == NULL) {
        dfu_running_semaphore = xSemaphoreCreateBinary();
    }
    if (dfu_break_semaphore == NULL) {
        dfu_break_semaphore = xSemaphoreCreateBinary();
    }
    while (1)
    {
        /* 阻塞等待DFU启动信号 */
        if (xSemaphoreTake(dfu_running_semaphore, portMAX_DELAY) == pdTRUE)
        {
            while (1)
            {
                dfu_schedule();       /* 执行DFU调度，处理固件包接收与写Flash */
                vTaskDelay(10);       /* 让出CPU 10ms，给BLE协议栈处理时间 */
                xSemaphoreTake(dfu_running_semaphore, 0); /* 非阻塞清理信号量 */
                if (xSemaphoreTake(dfu_break_semaphore, 0) == pdTRUE)
                {
                    break;            /* 收到中止信号，退出DFU调度循环 */
                }
            }
        }
    }
}

#if APP_LOG_STORE_ENABLE
/**
 * @brief 日志存储转储任务
 *
 * 持续调用 app_log_store_schedule() 将内存中的日志数据写入Flash存储。
 * 优先级低（configMAX_PRIORITIES - 3），不会影响传感器采集和BLE通信。
 */
static void log_store_dump_task(void *p_arg)
{
    while (1)
    {
        app_log_store_schedule();
    }
}
#endif

extern uint64_t bsp_timestamp_get(void);

/**
 * @brief RTC事件回调，每秒触发一次
 *
 * 当RTC 1秒定时到期时，向应用消息队列发送 MQ_EVENT_RTC_1S_TICK 事件。
 * app_thread 收到该事件后会转发 IMU、健康、PHAS 模块的周期性更新事件。
 *
 * @param p_evt RTC事件结构体指针
 */
static void app_rtc_evt_handler(app_rtc_evt_t *p_evt)
{
    if (p_evt->type == APP_RTC_EVT_TICK_ALARM)
    {
        /* 每秒向业务消息队列发送RTC滴答，驱动传感器轮询和IMU数据上报 */
        app_mqueue_send_event(MQ_EVENT_RTC_1S_TICK, OSAL_NO_WAIT);
//        APP_LOG_INFO("timestamp: %d", bsp_timestamp_get());
    }
}

/**
 * @brief 初始化系统日历时钟（RTC）
 *
 * 设置初始时间（2021-12-01 01:00:00），注册RTC事件回调，并配置1000ms定时触发。
 * RTC时间戳用作 GH3036 传感器数据的时间基准（通过 bsp_timestamp_get() 获取）。
 */
static void app_calendar_init(void)
{
    /* 设置初始日历时间（固件编译时间基准，实际产品应从NVM读取） */
    g_calendar_time.year = 21;
    g_calendar_time.mon  = 12;
    g_calendar_time.date = 1;
    g_calendar_time.hour = 1;
    g_calendar_time.min  = 00;
    g_calendar_time.sec  = 00;
    app_rtc_init(app_rtc_evt_handler);   /* 注册RTC事件回调 */
    app_rtc_init_time(&g_calendar_time); /* 写入初始时间 */
    
    app_rtc_setup_tick(1000);            /* 配置1000ms（1秒）定时中断 */
}

/**
 *****************************************************************************************
 * @brief 系统初始化任务（FreeRTOS启动后运行的第一个任务）
 *
 * 该任务在 FreeRTOS 调度器启动后立即执行，完成以下初始化：
 *   1. app_calendar_init()  - 初始化RTC日历时钟
 *   2. app_thread_init()    - 创建核心业务线程（健康/IMU/PHAS事件循环）
 *   3. xTaskCreate(dfu_schedule_task) - 创建OTA固件升级调度任务
 *   4. 可选：创建日志存储任务
 *   5. 自删除，释放512word栈空间
 *
 * @param arg 未使用
 *****************************************************************************************
 */
static void vStartTasks(void *arg)
{
    app_calendar_init();   /* 初始化RTC，为传感器时间戳提供基准 */
    app_thread_init();     /* 创建核心应用线程：注册传感器API，发送INIT事件启动GH3036 */
    /* 创建DFU固件升级调度任务（高优先级，保证OTA传输稳定） */
    xTaskCreate(dfu_schedule_task, "dfu_schedule_task", DFU_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 2, NULL);
#if APP_LOG_STORE_ENABLE
    /* 创建日志Flash存储任务（低优先级，后台写入） */
    xTaskCreate(log_store_dump_task, "log_store_dump_task", LOG_STORE_DUMP_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 3, NULL);
#endif
    vTaskDelete(NULL);     /* 初始化完成，自删除释放资源 */
}

/**
 *****************************************************************************************
 * @brief 主函数 - 系统唯一入口点
 *
 * 执行顺序：
 *   1. app_periph_init()        - 初始化所有外设（SPI/GPIO/UART/看门狗等）
 *   2. ble_stack_init()         - 初始化BLE协议栈，注册 ble_evt_handler 回调
 *   3. xTaskCreate(vStartTasks) - 创建启动任务（优先级0，最低）
 *   4. vTaskStartScheduler()    - 启动FreeRTOS调度器，后续逻辑全部在任务中执行
 *   5. for(;;)                  - 调度器运行后永远不会到达此处
 *
 *****************************************************************************************
 */
int main(void)
{
    app_periph_init();                                              /*<init user periph .*/
    ble_stack_init(ble_evt_handler, &heaps_table);                  /*< init ble stack*/

    xTaskCreate(vStartTasks, "create_task", 512, NULL, 0, NULL);    /*< create some demo tasks via freertos */
    vTaskStartScheduler();                                          /*< freertos run all tasks*/
    for (;;);                                                       /*< Never perform here */
}


/**
 * @brief 硬件按键事件处理函数（由BSP层调用）
 *
 * 将物理按键操作映射为健康传感器（GH3036）的启停命令，
 * 通过消息队列通知 app_thread 线程执行对应的传感器操作。
 *
 * 按键功能映射：
 *   - UP 单击  → 启动心率(HR) + 心率变异性(HRV) 测量
 *   - UP 双击  → 停止心率(HR) + 心率变异性(HRV) 测量
 *   - DOWN 单击 → 启动血氧(SpO2) 测量
 *   - DOWN 双击 → 停止血氧(SpO2) 测量
 *   - OK 单击  → 启动测试模式1（TEST1，当前映射为 GH_NO_FUNCTION）
 *   - OK 双击  → 停止测试模式1
 *
 * @param key_id         按键编号（BSP_KEY_UP_ID / BSP_KEY_DOWN_ID / BSP_KEY_OK_ID）
 * @param key_click_type 点击类型（单击/双击/长按）
 */
void app_key_evt_handler(uint8_t key_id, app_key_click_type_t key_click_type)
{
    
    switch (key_id){
        case BSP_KEY_UP_ID: {
            if (APP_KEY_SINGLE_CLICK == key_click_type) {
                /* 单击上键：发送事件启动心率+心率变异性测量（手动模式） */
                health_start_event_send(HEALTH_MODE_HR|HEALTH_MODE_HRV, false);
            } else if (APP_KEY_DOUBLE_CLICK == key_click_type) {
                /* 双击上键：发送事件停止心率+心率变异性测量 */
                health_stop_event_send(HEALTH_MODE_HR|HEALTH_MODE_HRV, false);
            } 
        } break;

        case BSP_KEY_DOWN_ID: {
            if (APP_KEY_SINGLE_CLICK == key_click_type) {
                /* 单击下键：启动血氧饱和度(SpO2)测量 */
                health_start_event_send(HEALTH_MODE_SPO2, false);
            } else if (APP_KEY_DOUBLE_CLICK == key_click_type) {
                /* 双击下键：停止血氧饱和度测量 */
                health_stop_event_send(HEALTH_MODE_SPO2, false);
            } 
        } break;
        
        case BSP_KEY_OK_ID: {
            if (APP_KEY_SINGLE_CLICK == key_click_type) {
                /* 单击OK键：启动测试模式，用于调试或自定义功能扩展 */
                health_start_event_send(HEALTH_MODE_TEST1, false);
            } else if (APP_KEY_DOUBLE_CLICK == key_click_type) {
                /* 双击OK键：停止测试模式 */
                health_stop_event_send(HEALTH_MODE_TEST1, false);
            }
        } break;
        default: break;
    }
}

