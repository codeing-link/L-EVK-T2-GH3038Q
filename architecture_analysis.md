# L-EVK-T2-GH3038Q 工程架构分析报告

## 分析范围

- `projects/ble_app_chelsea_a_freertos/` — 主应用
- `components/gh3036_sdk/` — GH3036 传感器 SDK（子模块）
- `components/core_framework/` — 核心业务框架（事件循环/消息队列）
- `components/sensors/` — 加速度计驱动（LIS2DW12）

---

## 1. 整体架构概览

### 分层设计

```
┌─────────────────────────────────────────────────────────┐
│                     应用业务层                            │
│  main.c  user_app.c  app_thread.c  app_thread_health.c  │
├─────────────────────────────────────────────────────────┤
│                  传感器适配/驱动层（移植层）               │
│   gh_demo.c                   ← 核心：函数指针注册        │
│   gh_hal_user_for_gr5526.c    ← SPI/I2C/时间戳实现       │
│   gh_app_user_for_gr5526.c    ← 算法结果发布回调         │
│   gh_protocol_user_for_gr5526.c ← 通信协议适配           │
├─────────────────────────────────────────────────────────┤
│               GH Health SDK（预编译库，只读）              │
│   gh_algo/ gh_app/ gh_hal/ gh_protocol/                 │
├─────────────────────────────────────────────────────────┤
│               GR5526 Platform SDK（官方SDK，只读）         │
│              platform/gr5526_sdk/                        │
└─────────────────────────────────────────────────────────┘
```

### 核心设计模式：消息队列驱动的单线程事件循环

整个应用采用两个并发层次：

1. **ISR 层**（硬件中断上下文）：GH3036 INT引脚 GPIO中断 → 向消息队列发送事件
2. **事件处理层**（app_thread 任务上下文）：从消息队列取出事件 → 串行分发

这避免了在中断上下文中直接访问 SPI 带来的竞态问题。

---

## 2. FreeRTOS 任务架构

| 任务名称 | 优先级 | 栈 | 职责 |
|---------|--------|-----|------|
| `create_task` | 0（启动后自删除） | 512W | 系统初始化入口 |
| `app_thread` | APP_THREAD_PRIORITY | 自定义 | **核心业务事件循环** |
| `dfu_schedule_task` | MAX-2 | 256W | BLE OTA 固件升级 |
| `log_store_dump_task` | MAX-3 | 512W | 日志Flash存储 |

**关键设计**：传感器操作（SPI读写、算法调用）全部在 `app_thread` 中串行执行，无需额外互斥锁。

---

## 3. GH3036 传感器初始化流程

### 3.1 完整调用链

```
main()
 ├─ app_periph_init()                      外设初始化（SPI/GPIO/UART等）
 ├─ ble_stack_init(ble_evt_handler, ...)   BLE协议栈启动
 ├─ xTaskCreate(vStartTasks)               创建启动任务
 └─ vTaskStartScheduler()                  启动FreeRTOS
      ↓  【FreeRTOS调度器接管】
vStartTasks()
 ├─ app_calendar_init()                    初始化RTC（1s定时，为传感器提供时间戳）
 ├─ app_thread_init()                      ← 核心：创建业务主线程
 ├─ xTaskCreate(dfu_schedule_task)
 └─ vTaskDelete(NULL)                      自删除
      ↓
app_thread()                               【业务主线程】
 ├─ app_mqueue_init()                      创建消息队列（容量20）
 ├─ health_register_api()                  ← 调用 gh_demo.c 实现
 │    └─ health_register_api_ctx(
 │          gh_app_demo_init,              初始化函数指针
 │          gh_app_demo_start,             启动函数指针
 │          gh_app_demo_stop,              停止函数指针
 │          gh_app_demo_int_process,       中断处理函数指针
 │          gh_app_demo_cfg_switch)        配置切换函数指针
 ├─ imu_register_api()                     注册加速度计API
 ├─ phas_register_api()                    注册步频算法API
 ├─ app_mqueue_send_event(MQ_EVENT_HEALTH_INIT)   触发芯片初始化
 └─ while(1) { app_mqueue_receive() ... }         进入事件循环
      ↓  【MQ_EVENT_HEALTH_INIT 事件触发】
health_chip_init()
 ├─ health_auto_timer_init()               创建自动启停定时器（5min/2min）
 ├─ api_ctx.afe_init()                     ← 调用 gh_app_demo_init()
 │    ├─ gh_demo_init()                    初始化GH SDK内核
 │    ├─ gh_hal_service_init()             初始化SPI总线 + INT引脚 + RESET引脚
 │    ├─ gh_protocol_init()               （可选）初始化通信协议
 │    └─ gh_app_demo_cfg_switch(0)         下载默认寄存器配置到GH3036芯片
 └─ health_bt_service_init()              初始化BLE健康数据服务
      ↓  【初始化完成后自动启动ADT佩戴检测】
health_start_event_send(HEALTH_MODE_ADT)
 └─ gh_app_demo_start(HEALTH_MODE_ADT)
      └─ gh_demo_function_ctrl()           GH3036开始光电采样
```

### 3.2 ADT 佩戴检测状态机

```
[初始化完成]
    ↓ 启动ADT
GH3036 ADT 采样中
    ↓ INT中断 → gh_hal_isr() → ADT算法
佩戴判断
  ├─ WEAR_ON_ADT  → health_wear_update_event_send(WEAR_EVENT_ON_ADT)
  │                → 启动 ready_mode 中的待测功能（NADT/HR等）
  └─ WEAR_OFF_ADT → 停止所有正在运行的测量功能
```

---

## 4. 数据交互流程（传感器 → BLE）

### 4.1 中断驱动数据流

```
GH3036 光电传感器
  │ [INT引脚上升沿]
  ↓ ISR（gh_int_callback）
app_mqueue_send(MQ_EVENT_HEALTH_INT_UPDATE)  ← 非阻塞，立即返回ISR
  │
  ↓ [app_thread 事件循环]
health_event_process(MQ_EVENT_HEALTH_INT_UPDATE)
health_interrupt_process()
  → api_ctx.afe_interrupt_process()
  → gh_app_demo_int_process()
  → gh_hal_isr()                    ← GH SDK中断服务例程
      ├─ SPI读取 FIFO 数据
      ├─ gh_hal_fifo_data_publish()  ← 原始数据回调
      │    └─ gh_demo_ghealth_data_set() 将PPG数据送入算法
      └─ [GH算法库运行 HR/HRV/SpO2]
           └─ gh_demo_data_publish()  ← 算法结果发布
                ├─ gh_protocol_process()       Goodix协议打包
                │    └─ gh_protocol_data_send() ← 【待接入BLE发送】
                └─ switch(frame->id)            按功能类型处理结果
```

### 4.2 当前 BLE 数据传输状态

> **注意**：`gh_protocol_data_send()` 目前是空实现（占位符），需要接入 BLE 发送接口：
> ```c
> void gh_protocol_data_send(void *data, int32_t size) {
>     // 待实现：调用 health_bt_service_send((uint8_t*)data, (uint16_t)size);
> }
> ```
> `health_bt_service_send()` 已在 `app_thread_health.c` 中实现，通过 `bt_ghealth_send()` 发送 BLE 通知。

### 4.3 结果输出路径（当前实现）

算法结果通过日志打印输出（`health_algo_data_hook`）：
- HR：`OSAL_LOG_INF("HR[%dS]: %d dBm", ...)`
- HRV：输出 RRI 数组
- SpO2：输出血氧百分比和R值
- NADT：输出佩戴状态和置信度

---

## 5. 关键设计决策分析

### 5.1 函数指针解耦（依赖注入）

`health_api_ctx_t` 结构体存储 5 个函数指针：
```c
typedef struct {
    afe_init_func_t            afe_init;
    afe_start_func_t           afe_start;
    afe_stop_func_t            afe_stop;
    afe_interrupt_process_func_t afe_interrupt_process;
    afe_config_switch_func_t   afe_config_switch;
} health_api_ctx_t;
```

**优点**：框架代码（app_thread_health.c）与具体传感器驱动（gh_demo.c）完全解耦，
可以在不修改框架的情况下替换传感器芯片（如 GH3036 → GH3036B）。

### 5.2 动态内存管理

算法结果和原始数据通过 `health_queue_malloc` / `health_queue_free` 管理：
- `MQ_EVENT_HEALTH_ALGO_UPDATE`：`sizeof(health_algo_data_t)` = ~24 bytes
- `MQ_EVENT_HEALTH_RAWDATA_UPDATE`：`sizeof(health_raw_data_fifo_t)` + `HEALTH_RAWDATA_SIZE * sizeof(health_raw_data_t)`

**注意**：队列容量只有 20，如果消费速度跟不上产生速度，事件会丢失。

### 5.3 时间戳机制

`bsp_timestamp_get()` 通过 RTC 日历时间转换为 Unix 时间戳（毫秒精度），
使用互斥锁（`gh_timestamp_mutex`）保护读取，避免 app_thread 和其他上下文并发访问。

---

## 6. 已添加注释的文件清单

| 文件 | 注释内容 |
|------|---------|
| `projects/.../Src/user/main.c` | 系统启动流程、任务创建、按键映射、RTC初始化 |
| `projects/.../Src/gh3036sdk/gh_demo.c` | GH3036初始化步骤、start/stop/cfg_switch逻辑、函数指针注册 |
| `components/core_framework/src/app_thread.c` | 事件循环设计、事件分发机制、初始化顺序 |
| `README.md` | 完整项目文档（架构/初始化/数据流/目录/配置/开发指南） |

---

## 7. 潜在改进建议

1. **BLE 数据传输**：`gh_protocol_data_send()` 需要实现，连接 `health_bt_service_send()`
2. **时间戳精度**：RTC初始时间硬编码为 2021-12-01，实际产品应通过 BLE 同步或SNTP校时
3. **队列溢出处理**：消息队列容量20较小，算法结果产生速率高时可能溢出
4. **软件SPI性能**：`CHEALSE_A_SOFT_SPI` 模式下SPI速率受限，建议在量产版本使用硬件SPI+DMA
5. **错误恢复**：`gh_hal_service_init()` 失败时 `s_init_flag=0`，但未实现重试机制
