# L-EVK-T2-GH3038Q

> **项目代号**：L-EVK-T2-GH3038Q  
> **平台**：Goodix GR5526 BLE SoC + FreeRTOS  
> **传感器**：GH3036（光电传感器，支持 HR / HRV / SpO2 / ADT / ECG 等）  
> **文档**：https://alidocs.dingtalk.com/i/nodes/1DKw2zgV2P7D273GsDR4Xbpp8B5r9YAn

---

## 软件架构

本项目基于 **GR5526 BLE SoC + FreeRTOS** 构建，集成了 Goodix GH3036 健康传感器 SDK，采用消息队列驱动的单线程事件循环架构。

### 整体分层结构

```
┌─────────────────────────────────────────────────────────┐
│                     应用业务层                            │
│  main.c  user_app.c  app_thread.c  app_thread_health.c  │
├─────────────────────────────────────────────────────────┤
│                  传感器适配/驱动层                         │
│   gh_demo.c  gh_hal_user_for_gr5526.c                   │
│   gh_app_user_for_gr5526.c  gh_protocol_user_for_gr5526.c│
├─────────────────────────────────────────────────────────┤
│                   GH Health SDK（库）                     │
│   components/gh3036_sdk/gh_algo  gh_app  gh_hal  gh_protocol│
├─────────────────────────────────────────────────────────┤
│               GR5526 Platform SDK（库）                   │
│              platform/gr5526_sdk/  （只读 API）           │
└─────────────────────────────────────────────────────────┘
```

### FreeRTOS 任务架构

| 任务名称           | 优先级                     | 栈大小  | 职责说明                              |
|--------------------|----------------------------|---------|---------------------------------------|
| `create_task`      | 0（最低，启动后自删除）     | 512W    | 系统初始化任务，完成后自删除           |
| `app_thread`       | APP_THREAD_PRIORITY        | 自定义  | **核心业务事件循环**（传感器+BLE事件） |
| `dfu_schedule_task`| configMAX_PRIORITIES - 2   | 256W    | BLE OTA 固件升级调度                  |
| `log_store_dump_task`| configMAX_PRIORITIES - 3 | 512W    | 日志 Flash 存储（可选编译）           |

---

## 初始化流程

### GH3036 传感器初始化调用链

```
main()
 ├─ app_periph_init()          // 外设初始化（SPI/GPIO/UART/RTC）
 ├─ ble_stack_init()           // BLE协议栈初始化
 └─ xTaskCreate(vStartTasks)   // 创建启动任务
      └─ vStartTasks()
           ├─ app_calendar_init()   // 初始化RTC日历时钟（1s定时）
           └─ app_thread_init()     // 创建核心业务线程
                └─ app_thread()
                     ├─ app_mqueue_init()        // 创建消息队列（容量20）
                     ├─ health_register_api()    // 注册GH3036驱动函数指针
                     │    └─ health_register_api_ctx(
                     │          gh_app_demo_init,     // 初始化
                     │          gh_app_demo_start,    // 启动采样
                     │          gh_app_demo_stop,     // 停止采样
                     │          gh_app_demo_int_process, // 中断处理
                     │          gh_app_demo_cfg_switch)  // 配置切换
                     ├─ 发送 MQ_EVENT_HEALTH_INIT
                     │    └─ health_chip_init()
                     │         └─ gh_app_demo_init()
                     │              ├─ gh_demo_init()           // SDK核心初始化
                     │              ├─ gh_hal_service_init()    // SPI/INT引脚初始化
                     │              └─ gh_app_demo_cfg_switch(0) // 下载默认寄存器配置
                     └─ 进入事件循环 while(1)
```

### 标志性状态：ADT（佩戴检测）自动触发

系统初始化完成后会自动启动 `HEALTH_MODE_ADT`（佩戴检测），当检测到用户佩戴后：
1. 触发 `WEAR_EVENT_ON_ADT` 事件
2. 自动启动 `HEALTH_MODE_NADT`（精细佩戴检测）
3. 如有 `ready_mode` 中待启动的功能，自动开始测量

---

## 数据交互流程

### GH3036 传感器数据 → BLE 传输路径

```
GH3036 传感器 (SPI接口)
  │  [INT引脚中断]
  ▼
gh_int_callback()  ──ISR──▶  app_mqueue_send(MQ_EVENT_HEALTH_INT_UPDATE)
                                     │
                                     ▼  [app_thread 事件循环]
                              health_event_process()
                                     │
                                     ▼
                              health_interrupt_process()
                                     │
                                     ▼
                              gh_app_demo_int_process()
                                     │
                                     ▼
                              gh_hal_isr()  ──SPI读取──▶ GH3036 FIFO
                                     │
                                     ▼
                              gh_hal_fifo_data_publish()  // 原始PPG数据
                                     │
                                     ▼
                              gh_demo_ghealth_data_set()  // 送入算法
                                     │
                                     ▼
                              GH算法库运算 (HR/HRV/SpO2)
                                     │
                                     ▼
                              gh_demo_data_publish()      // 算法结果发布
                                     │
                            ┌────────┴─────────┐
                            ▼                   ▼
                   gh_protocol_process()   health_queue_algo_send()
                   (Goodix私有协议打包)    (通过消息队列推送到App层)
                            │                   │
                            ▼                   ▼
                   gh_protocol_data_send()  health_algo_data_hook()
                   (待接入BLE发送接口)      (日志打印HR/SpO2/HRV结果)
```

### 按键触发测量示例

| 按键操作   | 发送事件                              | 最终效果             |
|------------|---------------------------------------|----------------------|
| UP 单击    | `health_start_event_send(HR\|HRV)`   | 启动心率+心率变异性  |
| UP 双击    | `health_stop_event_send(HR\|HRV)`    | 停止心率+心率变异性  |
| DOWN 单击  | `health_start_event_send(SPO2)`      | 启动血氧饱和度测量   |
| DOWN 双击  | `health_stop_event_send(SPO2)`       | 停止血氧饱和度测量   |

---

## 目录结构

```
l-evk-t2-gh3038-q-qb/
├── projects/
│   └── ble_app_chelsea_a_freertos/       # 主应用工程（本工程核心）
│       └── Src/
│           ├── user/
│           │   ├── main.c               # 系统入口：外设初始化、BLE启动、任务创建
│           │   ├── user_app.c           # BLE事件处理、GAP参数、广播包配置
│           │   ├── user_app.h
│           │   ├── FreeRTOSConfig.h     # FreeRTOS配置（堆大小、优先级数量等）
│           │   └── watcher.c            # FreeRTOS任务运行时统计（调试工具）
│           ├── gh3036sdk/               # GH3036 SDK平台适配层
│           │   ├── gh_demo.c            # ★ 传感器初始化/启停控制核心
│           │   ├── gh_demo.h
│           │   ├── gh_hal_user_for_gr5526.c  # GR5526平台HAL实现（SPI/INT/时间戳）
│           │   ├── gh_hal_io_config_for_gr5526.h  # IO引脚配置宏定义
│           │   ├── gh_app_user_for_gr5526.c  # 算法结果发布、佩戴事件处理
│           │   ├── gh_protocol_user_for_gr5526.c  # 通信协议适配
│           │   ├── gh_reg_lists.c       # GH3036寄存器配置列表
│           │   └── gh_reg_lists.h
│           └── sensor/
│               └── lis2dw12/            # 加速度计驱动（用于运动伪影抑制）
│                   ├── lis2dw12.c
│                   └── lis2dw12.h
│
├── components/
│   ├── core_framework/                  # 核心应用框架（事件队列+线程管理）
│   │   ├── inc/
│   │   │   ├── app_thread.h             # 主线程接口
│   │   │   ├── app_thread_health.h      # 健康模块事件处理接口
│   │   │   ├── app_mqueue.h             # 消息队列接口
│   │   │   ├── app_mqueue_health.h      # 健康模块消息定义
│   │   │   └── app_health_type_for_chealse_a.h  # Chelsea A平台模式枚举
│   │   └── src/
│   │       ├── app_thread.c             # ★ 应用主事件循环
│   │       ├── app_thread_health.c      # ★ 健康模块事件处理（状态机）
│   │       ├── app_mqueue.c             # 消息队列实现
│   │       └── app_mqueue_health.c      # 健康模块消息发送/内存管理
│   ├── gh3036_sdk/                      # GH Health SDK（子模块，只读）
│   │   ├── gh_algo/                     # 心率/SpO2/HRV算法库（预编译）
│   │   ├── gh_app/                      # 算法框架应用层
│   │   ├── gh_hal/                      # 硬件抽象层接口
│   │   └── port/                        # 平台移植接口
│   └── sensors/                         # 运动传感器驱动（子模块）
│       └── sensor/
│           └── lis2dw12/                # ST LIS2DW12 加速度计
│
└── platform/
    └── gr5526_sdk/                      # Goodix GR5526 官方SDK（只读，不修改）
```

---

## 关键配置文件

### IO 引脚配置（`gh_hal_io_config_for_gr5526.h`）

| 信号       | IO类型          | 引脚          | 说明             |
|------------|-----------------|---------------|------------------|
| GH_RST     | APP_IO_TYPE_GPIOA | APP_IO_PIN_10 | GH3036 硬件复位  |
| GH_INT     | APP_IO_TYPE_AON   | APP_IO_PIN_0  | GH3036 中断输入  |
| SPI_CS     | APP_IO_TYPE_GPIOA | APP_IO_PIN_7  | SPI 片选（软件控制）|
| SPI_CLK    | APP_IO_TYPE_GPIOA | APP_IO_PIN_4  | SPI 时钟         |
| SPI_MOSI   | APP_IO_TYPE_GPIOA | APP_IO_PIN_5  | SPI 数据输出     |
| SPI_MISO   | APP_IO_TYPE_GPIOA | APP_IO_PIN_6  | SPI 数据输入     |

> 支持软件 SPI 模式（定义 `CHEALSE_A_SOFT_SPI=1`）和 DMA 加速 SPI 模式。

### BLE 广播配置（`user_app.c`）

- **设备名称**：`Goodix_Tem_OS`
- **广播间隔**：100ms（慢速广播，160×0.625ms）
- **已注册服务**：OTA 服务（固件升级）
- **连接参数**：200ms–325ms 连接间隔，4s 超时

### 自动测量定时器（`app_thread_health.h`）

| 定时器              | 默认时间 | 说明               |
|---------------------|----------|--------------------|
| `AutoStartTimer`    | 5 分钟   | 自动启动心率测量   |
| `AutoStopTimer`     | 2 分钟   | 自动停止心率测量   |

---

## 开发环境

### 编译工具支持
- **Keil MDK 5**：`projects/ble_app_chelsea_a_freertos/Keil_5/`
- **GCC/Make**：`projects/ble_app_chelsea_a_freertos/GCC/`

### 关键宏开关

| 宏定义                  | 说明                                      |
|-------------------------|-------------------------------------------|
| `GH_INTERFACE_TYPE`     | 通信接口：`GH_INTERFACE_SPI_SW_CS` 或 `GH_INTERFACE_I2C` |
| `CHEALSE_A_SOFT_SPI`    | =1 启用软件SPI；=0 使用硬件SPI+DMA       |
| `GH_SUPPORT_HARD_RESET` | 是否使用硬件复位引脚控制GH3036            |
| `GH_ISR_MODE`           | `INTERRUPT_MODE`：使用GPIO中断触发数据读取 |
| `GH_PROTOCOL_EN`        | =1 启用Goodix私有通信协议                  |
| `GH_USE_SDK_APP`        | =1 使用SDK算法框架                         |
| `APP_LOG_STORE_ENABLE`  | 启用日志Flash存储                          |

---

## 扩展开发指南

### 新增健康测量功能
1. 在 `gh_reg_lists.c` 中添加对应的寄存器配置
2. 在 `app_health_type_for_chealse_a.h` 中添加功能枚举映射
3. 在 `app_thread_health.c` 的 `health_algo_data_hook()` 中添加结果处理逻辑
4. 在 `main.c` 的 `app_key_evt_handler()` 中绑定按键触发

### 接入 BLE 数据发送
在 `gh_protocol_user_for_gr5526.c` 的 `gh_protocol_data_send()` 中调用 BLE 通知接口：
```c
void gh_protocol_data_send(void *data, int32_t size)
{
    // 调用BLE通知接口发送算法结果
    health_bt_service_send((uint8_t*)data, (uint16_t)size);
}
```

### 调试技巧
- 使能 `GH_LOG_DEBUG_ENABLE` 宏开启SDK内部调试日志
- 使能 `GH_DEMO_DATA_LOG_EN` 查看每帧PPG原始数据和AGC状态
- `watcher.c` 中的 `Goodix_Watcher_Task()` 会每100ms打印 FreeRTOS 任务运行时统计

---

## 代码注释补丁包

本仓库在 [`docs/patches/`](docs/patches/) 目录下提供了一个**一键式代码注释补丁**，
包含对以下 4 个核心文件添加的详细中文架构注释：

| 补丁覆盖的文件 | 注释内容 |
|----------------|---------|
| `projects/.../Src/user/main.c` | 系统启动流程、RTC初始化、DFU信号量、按键映射 |
| `projects/.../Src/gh3036sdk/gh_demo.c` | GH3036初始化步骤、函数指针注册原理、start/stop逻辑 |
| `components/core_framework/src/app_thread.c` | 事件循环设计、事件分发机制、各模块初始化顺序 |
| `README.md` | 完整项目文档（当前文件） |

### 补丁文件说明

```
docs/patches/
├── 0001-add-zh-comments-main-repo.patch   # 主仓库补丁（main.c / gh_demo.c / README.md）
└── 0002-add-zh-comments-core-framework.patch  # 子模块补丁（app_thread.c）
```

### 一键应用补丁

> **前提**：确保工作区干净（`git status` 无未提交修改）

```bash
# 第一步：进入项目根目录
cd /path/to/l-evk-t2-gh3038-q-qb

# 第二步：应用主仓库补丁（main.c / gh_demo.c / README.md）
git apply docs/patches/0001-add-zh-comments-main-repo.patch

# 第三步：应用子模块补丁（components/core_framework/src/app_thread.c）
git -C components/core_framework apply ../../docs/patches/0002-add-zh-comments-core-framework.patch
```

### 验证补丁已应用

```bash
# 检查主仓库
git diff --stat

# 检查子模块
git -C components/core_framework diff --stat
```

### 回滚补丁（如需撤销）

```bash
# 撤销主仓库补丁
git apply -R docs/patches/0001-add-zh-comments-main-repo.patch

# 撤销子模块补丁
git -C components/core_framework apply -R ../../docs/patches/0002-add-zh-comments-core-framework.patch
```

### 常见问题

**Q：打补丁时报 `error: patch does not apply`**

补丁是基于特定 commit（`7f4d91c`）生成的。若当前代码已有改动，可加 `--3way` 参数尝试三路合并：
```bash
git apply --3way docs/patches/0001-add-zh-comments-main-repo.patch
git -C components/core_framework apply --3way ../../docs/patches/0002-add-zh-comments-core-framework.patch
```

**Q：子模块路径不对**

确认子模块已初始化：
```bash
git submodule update --init --recursive
```

---

## 参与贡献

1. Fork 本仓库
2. 新建 `Feat_xxx` 或 `Fix_xxx` 分支
3. 提交代码并添加详细注释
4. 新建 Pull Request，描述变更内容
