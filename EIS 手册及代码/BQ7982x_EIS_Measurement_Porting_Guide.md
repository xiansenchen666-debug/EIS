# BQ7982x EIS 测量功能移植指南

本指南旨在指导如何将 BQ7982x 的 **EIS (电化学阻抗谱) 测量功能** 从原 TI C2000 平台移植到国民技术等通用 MCU 上。

**核心目标**：剥离所有与功率控制（PWM 生成、PR 控制器、主动均衡）相关的代码，仅保留指挥 BQ7982x 进行测量并读取结果的核心逻辑。

---

## 1. 整体移植策略

*   **保留**: BQ7982x 的核心驱动库 (`bq7982x.c/h`, `bq7982x_app.c/h`)，以及上层的 EIS 状态机逻辑。
*   **替换**: 底层的 SPI 接口驱动、GPIO 控制函数、延时函数。
*   **删除**: 所有 EPWM 配置、DDS（正弦波生成算法）、PR 控制算法、PackBalance 均衡逻辑。

---

## 2. 需要移植的文件与模块

请将以下文件或代码段复制到新的 MCU 工程中：

### A. 核心驱动层 (直接复用，需微调底层接口)

这部分代码是操作 BQ7982x 的核心，与 MCU 平台无关，只需适配底层通信接口。

1.  **`libraries/BQ7982x/bq7982x.c` & `.h`**
    *   **功能**: 基础的寄存器读写、CRC 校验、命令打包。
    *   **移植点**:
        *   `WriteReg`, `ReadReg`: 这两个函数底层调用了原平台的 `SPI_Transmit`。你需要将其替换为国民技术 SDK 的 SPI 发送/接收函数 (例如 `SPI_I2S_TransmitData` 等)。
        *   `delayus`, `delayms`: 替换为国民技术 MCU 的延时实现。

2.  **`libraries/BQ7982x/bq7982x_app.c` & `.h`**
    *   **功能**: 具体的应用功能，包括 EIS 的配置、触发和计算。
    *   **关键函数 (必须保留)**:
        *   `EIS_Para_Calculation(...)`: **算法核心**。根据目标频率 (如 1kHz)，自动计算 BQ 芯片需要的采样率、DFT 长度等参数。此函数是纯数学运算，直接拷贝。
        *   `EIS_Config(...)`: 将计算好的参数写入 BQ 寄存器。
        *   `EIS_PWM(...)`: *注意：名字有误导性*，实际功能是启动 BQ 内部的 ADC 和 DFE（数字前端），必须保留。
        *   `EIS_SMART_FREEZE(...)`: 发送命令触发测量开始 (Start DFT)。
        *   `EISCompleteCheck(...)`: 查询测量是否完成。
        *   `Read_EIS_CV(...)` / `Read_EIS_CC(...)`: 读取电压和电流的 DFT 结果（实部/虚部）。
        *   `EIS_Z_Cal(...)`: **计算核心**。利用读取到的实部虚部，计算最终的阻抗模值和相位。

### B. 业务逻辑层 (参考实现，需重写)

这部分逻辑原本位于 `project_main.c` 中，你需要参考它在新的 MCU 上重写任务调度。

1.  **EIS 状态机 (State Machine)**
    *   你需要创建一个任务或函数，按顺序执行以下步骤（参考 `project_main.c` 中的逻辑）：
        1.  **配置**: 调用 `EIS_Para_Calculation` -> `EIS_Config` -> `EIS_PWM`。
        2.  **等待**: 延时 `dfe_wait_time` (该时间由 `EIS_Para_Calculation` 计算得出)。
        3.  **触发**: 调用 `EIS_SMART_FREEZE`。
        4.  **等待**: 延时 `dft_wait_time`。
        5.  **读取**: 循环调用 `EISCompleteCheck` 直到完成 -> `Read_EIS_CV/CC` -> `EIS_Z_Cal`。

---

## 3. 不需要移植的部分 (剔除)

这些代码与 MCU 产生激励信号或功率控制有关。既然只做测量（假设外部有信号源，或者用其他方式产生激励），以下部分都可以删除：

*   ❌ **`packbalance.c` / `.h`**: 全删。这是控制功率管做均衡的逻辑。
*   ❌ **`project_main.c` 中的 `INT_Trig_EPWM_ISR`**: 全删。这是产生 PWM 波形的中断服务程序。
*   ❌ **DDS 相关**: `dds_sine_gen_t`, `sin_table_float`, `dds_get_sample_float`。除非你要用国民技术的 DAC 或 PWM 产生正弦波，否则不需要。
*   ❌ **SFO 库 / HRPWM 配置**: 全删。这是 TI C2000 特有的高精度 PWM 库。

---

## 4. 移植步骤总结

1.  **搭建工程**: 在国民技术开发环境建立新工程，配置好 **SPI** (主模式, 模式1或模式0, 速率 <5MHz) 和 **UART** (用于打印结果)。
2.  **拷贝文件**: 把 `bq7982x.c/.h` 和 `bq7982x_app.c/.h` 加入工程。
3.  **适配接口**:
    *   在 `bq7982x.c` 中找到 `WriteReg` 和 `ReadReg`。
    *   把其中的 `SPI_Write` / `SPI_Read` 替换成国民技术的 `SPI_Transmit` 等函数。
    *   确保片选 (CS) 引脚控制正确。
4.  **编写主逻辑**:

    ```c
    // 伪代码示例
    void main() {
        SPI_Init();
        BQ_Init(); // 唤醒、自动编址

        while(1) {
            // 假设我们要测 1kHz
            float freq = 1000.0;

            // 1. 计算参数 & 配置
            EIS_Para_Calculation(0, &gBQDev[0], freq);
            EIS_Config(0, &gBQDev[0], FRMWRT_ALL_W);
            EIS_PWM(0, &gBQDev[0], FRMWRT_ALL_W); // 启动前端

            // 2. 等待 DFE 稳定 (简单起见可以用延时，实际可以用定时器)
            Delay_ms(gBQDev[0].dfe_wait_time * 1000);

            // 3. 触发测量
            EIS_SMART_FREEZE(0, &gBQDev[0], buf, FRMWRT_ALL_R);

            // 4. 等待 DFT 计算
            Delay_ms(gBQDev[0].dft_wait_time * 1000);

            // 5. 读取结果
            if(EISCompleteCheck(...) == 0) {
                 Read_EIS_CV(...);
                 Read_EIS_CC(...);
                 EIS_Z_Cal(...);

                 // 打印结果
                 printf("Freq: %.1f, Z_Mag: %.4f, Z_Phase: %.4f\n",
                        freq, result_M[0], result_P[0]);
            }
        }
    }
    ```

---

## 5. 关键提醒：同步问题

**BQ7982x 的 DFT 测量非常依赖于采样时刻与激励信号的同步。**

*   **原方案**: MCU 同时产生 PWM 和发送 "Smart Freeze" 命令，以此保证同步。
*   **移植注意**:
    *   如果你只移植测量部分，而激励信号是外部产生的（比如电化学工作站），你必须确保 **BQ7982x 开始测量 (Smart Freeze)** 的时刻与 **外部激励信号的相位** 是锁定的。
    *   否则测出来的 **相位（Phase）** 会乱跳，只有 **模值（Magnitude）** 是准的。
    *   如果激励也是由国民技术 MCU 的 DAC/PWM 产生的，那你需要在产生激励的同时发送 SPI 命令触发 BQ。
