/**
 * @file gh_demo.c
 * @brief GH3036 传感器演示初始化与控制封装（GR5526平台专用）
 *
 * 本文件是 GH Health SDK 与上层应用框架（app_thread / health_event_process）之间的
 * 适配中间层，主要职责：
 *
 *   1. 封装 SDK 的 init/start/stop/int_process/cfg_switch 接口
 *   2. 通过 health_register_api() 将上述 5 个函数指针注册到 app_thread_health 的
 *      health_api_ctx_t 中，供事件驱动框架调用
 *   3. 维护 s_func_en（功能使能位掩码）与 current_cfg_index（当前配置索引）
 *      两个关键状态变量
 *
 * GH3036 初始化调用链：
 *   MQ_EVENT_HEALTH_INIT
 *     -> health_chip_init()          (app_thread_health.c)
 *        -> api_ctx.afe_init()       -> gh_app_demo_init()
 *              -> gh_demo_init()          初始化GH SDK核心
 *              -> gh_hal_service_init()   初始化HAL层（SPI/INT引脚）
 *              -> gh_demo_config_write()  下载寄存器配置列表
 */

#include "gh_demo.h"
#include "gh_reg_lists.h"

#include "app_thread.h"

/** 传感器功能使能位掩码（bit对应各健康功能：HR/HRV/SpO2/ADT等） */
static gh_function_en_union_t s_func_en; 

/** 当前已下载到芯片的寄存器配置列表索引（255表示未初始化） */
static uint8_t current_cfg_index = 255;

/** GH SDK 初始化完成标志（0=未初始化, 1=已初始化） */
static uint8_t s_init_flag = 0;

/**
 * @brief 初始化 GH3036 传感器（由 health_chip_init 通过函数指针调用）
 *
 * 完成以下步骤：
 *   1. gh_demo_init()         - 初始化GH SDK内核（分配内存、清零状态）
 *   2. gh_hal_service_init()  - 初始化HAL服务层（SPI总线、INT中断引脚、RESET引脚）
 *   3. gh_protocol_init()     - （可选）初始化Goodix私有通信协议层
 *   4. gh_app_demo_cfg_switch(0) - 下载默认配置（g_reg_lists[0]）到GH3036芯片寄存器
 *   5. gh_demo_function_get() - 读取当前芯片支持的功能位（用于调试验证）
 */
void gh_app_demo_init(void)
{
    int ret = GH_API_OK;
    /* 步骤1: 初始化GH SDK核心 */
    if(GH_API_OK == gh_demo_init())
    {
        GH_LOG_LVL_DEBUG("gh demo init ok!\r\n");
    }
    else
    {
        GH_LOG_LVL_ERROR("gh demo init fail!\r\n");
        ret = GH_API_INIT_FAIL_ALREADY_INIT;
    }
    /* 步骤2: 初始化HAL服务（SPI/I2C总线 + 中断引脚） */
    ret = GH_RET_HAL_ERR_GET(gh_hal_service_init());
    if(GH_SERVICE_OK == ret)
    {
      GH_LOG_LVL_DEBUG("gh hal service init ok!\r\n");  
    }
    else
    {
        GH_LOG_LVL_ERROR("gh hal service init fail = %d!\r\n", ret);
    }
#if (1 == GH_PROTOCOL_EN)
    /* 步骤3: （可选）初始化Goodix RPC通信协议 */
    gh_protocol_init();
#endif
    GH_LOG_LVL_DEBUG("SDK version: %s\r\n", gh_sdk_version_get());
    
    if (GH_API_OK == ret)
    {
        s_init_flag = 1;
        gh_hal_delay_ms(10);
        /* 步骤4: 下载默认寄存器配置（索引0）到GH3036芯片 */
        gh_app_demo_cfg_switch(0);
        gh_hal_delay_ms(10); 
        GH_LOG_LVL_DEBUG("gh demo config download ok!\r\n");
        s_func_en.bits = 0;
        /* 步骤5: 读取芯片支持的功能位并打印（调试用） */
        gh_demo_function_get(&s_func_en);
        GH_LOG_LVL_DEBUG("s_func_en.bits = %X!\r\n", s_func_en.bits);
        s_func_en.bits = 0;  /* 清零，等待应用层主动设置功能位 */
    }
    else 
    {
        s_init_flag = 0;
    }
}

/**
 * @brief 反初始化 GH3036（停止所有采样，释放SDK内部资源）
 */
void gh_app_demo_deinit(void)
{
    if(GH_API_OK == gh_demo_deinit())
    {
        s_init_flag = 0;
        GH_LOG_LVL_DEBUG("gh demo deinit ok!\r\n");
    }
    else
    {
        GH_LOG_LVL_ERROR("gh demo deinit fail!\r\n");
    }
}

/**
 * @brief 启动指定健康功能（由 health_start_mode 通过函数指针调用）
 *
 * 通过或操作累积功能位，同时使能加速度计辅助（gsensor），
 * 然后调用 gh_demo_function_ctrl() 将功能位写入芯片使其开始采样。
 *
 * @param mode 功能掩码（HEALTH_MODE_HR / HEALTH_MODE_SPO2 / HEALTH_MODE_HRV 等）
 *             对应 GH SDK 中的 GH_FUNCTION_HR / GH_FUNCTION_SPO2 等枚举值
 */
void gh_app_demo_start(uint32_t mode)
{
    if (0 == s_init_flag) {
        GH_LOG_LVL_ERROR("[%s]gh sdk no init!\r\n", __FUNCTION__);
        return;
    }
    s_func_en.bits |= mode;  /* 累积功能位（支持同时启动多个功能） */
    gh_assist_en_union_t assist;
    assist.bits = 0;
    assist.assist.assist_gsensor_en = 1;  /* 使能加速度计辅助（运动伪影抑制） */
    gh_demo_assist_config(&s_func_en, &assist);
    /* 将功能位写入SDK并启动芯片采样 */
    gh_demo_function_ctrl(&s_func_en);
}

/**
 * @brief 停止指定健康功能（由 health_stop_mode 通过函数指针调用）
 *
 * @param mode 要停止的功能掩码
 */
void gh_app_demo_stop(uint32_t mode)
{
    if (0 == s_init_flag) {
        GH_LOG_LVL_ERROR("[%s]gh sdk no init!\r\n", __FUNCTION__);
        return;
    }
    s_func_en.bits &= ~mode;         /* 清除对应功能位 */
    gh_demo_function_ctrl(&s_func_en); /* 更新芯片采样功能配置 */
}

/**
 * @brief 切换 GH3036 寄存器配置列表（用于切换测量参数集）
 *
 * GH3036 支持多套寄存器配置（存储在 g_reg_lists[]），例如：
 *   - 配置0：标准心率测量参数
 *   - 配置1：高精度SpO2参数
 * 每次切换会将整个寄存器列表重新下载到芯片，切换前无需手动停止采样。
 *
 * @param index 配置索引（需 < g_reg_lists_max_size）
 */
void gh_app_demo_cfg_switch(uint8_t index)
{
    if (0 == s_init_flag) {
        GH_LOG_LVL_ERROR("[%s]gh sdk no init!\r\n", __FUNCTION__);
        return;
    }
    /* 仅在索引变化时才下载，避免重复写入带来的延迟 */
	if ((index != current_cfg_index) && (index < g_reg_lists_max_size)) {
        current_cfg_index = index;
        /* 将配置列表中的寄存器数组写入GH3036芯片 */
        gh_demo_config_write ((gh_config_reg_t *) g_reg_lists[index].reg_cfg, g_reg_lists[index].reg_cfg_len);
    }
}

/**
 * @brief GH3036 中断处理（由 health_interrupt_process 通过函数指针调用）
 *
 * 当 GH3036 的 INT 引脚触发中断时（通过 gh_int_callback -> MQ_EVENT_HEALTH_INT_UPDATE
 * 消息路径到达），调用此函数在应用任务上下文中（非ISR）处理中断。
 *
 * gh_hal_isr() 内部会：
 *   1. 读取 FIFO 数据 -> 触发 gh_hal_fifo_data_publish
 *   2. 调用算法处理  -> 触发 gh_demo_data_publish（结果发布）
 */
void gh_app_demo_int_process(void)
{
    if (0 == s_init_flag) {
        GH_LOG_LVL_ERROR("[%s]gh sdk no init!\r\n", __FUNCTION__);
        return;
    }
    gh_hal_isr();  /* 执行GH SDK中断服务例程：读FIFO + 运行算法 */
}

/**
 * @brief 注册 GH3036 驱动 API 到应用框架
 *
 * 将本文件中的 5 个核心函数指针注册到 health_api_ctx_t，
 * 供 app_thread_health.c 的事件驱动框架通过统一接口调用，
 * 实现了传感器驱动与业务框架的解耦。
 *
 * 调用链：
 *   vStartTasks -> app_thread_init -> app_thread创建
 *   -> app_thread: health_register_api()   <-- 本函数被调用
 *   -> health_register_api_ctx(init, start, stop, int_process, cfg_switch)
 */
void health_register_api(void) {
    health_register_api_ctx(
        gh_app_demo_init,         /* AFE初始化 */
        gh_app_demo_start,        /* 启动采样功能 */
        gh_app_demo_stop,         /* 停止采样功能 */
        gh_app_demo_int_process,  /* 中断处理 */
        gh_app_demo_cfg_switch    /* 配置切换 */
        );
}

