**48MHz 高稳定相参基准源文献下载清单**

本清单对应 `48MHz相参基准源_文献导入.ris`，用于后续补下载 PDF 附件。
当前运行环境中 PowerShell、curl 和 Node fetch 下载 PDF 均失败，但网页检索可读。

1. Analog Devices, MT-008: Converting Oscillator Phase Noise to Time Jitter
   - URL: https://www.analog.com/media/en/training-seminars/tutorials/MT-008.pdf
   - 用途：相位噪声积分换算 RMS jitter，支撑 ADC 时钟指标。

2. Analog Devices, AN-756: Sampled Systems and the Effects of Clock Phase Noise and Jitter
   - URL: https://www.analog.com/media/en/technical-documentation/application-notes/AN-756.pdf
   - 用途：采样系统中相噪/抖动对频谱和 SNR 的影响。

3. Texas Instruments, Clock jitter analyzed in the time domain, Part 1
   - URL: https://www.ti.com/lit/an/slyt379/slyt379.pdf
   - 用途：时域抖动定义、随机抖动和系统误差分析。

4. Analog Devices, HMC7044 Datasheet
   - URL: https://www.analog.com/media/en/technical-documentation/data-sheets/hmc7044.pdf
   - 用途：端机内多路低抖动时钟、SYSREF、JESD204B/C 同步。

5. Texas Instruments, LMK04828 Datasheet
   - URL: https://www.ti.com/lit/ds/symlink/lmk04828.pdf
   - 用途：端机内双环 PLL 抖动清理、多路 ADC/FPGA/PLL 时钟分配。

6. Analog Devices, ADCLK948 Datasheet
   - URL: https://www.analog.com/media/en/technical-documentation/data-sheets/ADCLK948.pdf
   - 用途：近距离低偏斜 LVPECL 参考时钟扇出。

7. Li et al., A simple scheme of low phase noise microwave synthesizers based on the sub-sampling PLL
   - URL: https://arxiv.org/pdf/1810.03803
   - 用途：低相噪 OCXO 参考锁相到微波源的公开实现案例。

8. Li et al., A low phase noise microwave source for high performance CPT Rb atomic clock
   - URL: https://arxiv.org/pdf/2103.02129
   - 用途：OCXO + DDS/频率综合低相噪链路设计案例。
