**48MHz 相参基准源论文优先阅读清单**

**一、必须读：直接支撑双端机相参和基准源指标**

1. Rubiola, Enrico. The Leeson Effect: Phase Noise in Quasilinear Oscillators. 2005.
   - 链接：https://arxiv.org/pdf/physics/0502143
   - 价值：解释振荡器相噪来源、Leeson 模型、Q 值与近载波相噪关系。
   - 对本项目用途：用于写清 48MHz OCXO/VCXO 为什么要低相噪、低调谐灵敏度、低电源噪声。

2. Rubiola, Enrico; Giordano, Vincent; Volyanskiy, Kirill; Larger, Laurent. Phase and Frequency Noise Metrology. 2008.
   - 链接：https://arxiv.org/pdf/0812.0180
   - 价值：相位噪声、频率稳定度、桥式测量和相关测量综述。
   - 对本项目用途：用于制定 48MHz 相噪测试、频稳测试和验收方法。

3. Riley, W. J. Handbook of Frequency Stability Analysis. NIST SP 1065. 2008.
   - 链接：https://nvlpubs.nist.gov/nistpubs/Legacy/SP/nistspecialpublication1065.pdf
   - 价值：Allan deviation、TDEV、MTIE、积分相位抖动等指标体系。
   - 对本项目用途：用于把“高稳定”从口号变成可测指标。

4. Merlo, Jason M.; Mghabghab, Serge R.; Nanzer, Jeffrey A. Wireless Picosecond Time Synchronization for Distributed Antenna Arrays. 2022.
   - 链接：https://arxiv.org/pdf/2206.08457
   - 价值：分布式阵列皮秒级时间同步实验。
   - 对本项目用途：支撑两个端机同步流程、线缆延迟/固定相位校准、相参复现性验证。

5. Rashid, Mohammed; Nanzer, Jeffrey A. Frequency and Phase Synchronization in Distributed Antenna Arrays Based on Consensus Averaging and Kalman Filtering. 2022.
   - 链接：https://arxiv.org/pdf/2201.08931
   - 价值：分布式阵列中频率漂移、相位抖动和估计误差建模。
   - 对本项目用途：支撑双端机相位误差预算和数字域补偿算法。

6. Kou, Jialun; Bauduin, Marc; Bourdoux, Andre; Pollin, Sofie. Distributed PMCW Radar Network in Presence of Phase Noise. 2024.
   - 链接：https://arxiv.org/pdf/2405.09680
   - 价值：分析分布式雷达网络中相关/不相关相位噪声对 Range-Doppler 图的影响。
   - 对本项目用途：用于说明两个端机独立本振会导致相噪不相关，必须同源或做严格同步补偿。

**二、建议读：支撑低相噪频综与时钟链路设计**

7. Li, Wenbing; Du, Yuanbo; Li, Hui; Lu, Zehuang. A Low Phase Noise Microwave Frequency Synthesizer Based on Parameters Optimized NLTL for Cs Fountain Clock. 2018.
   - 链接：https://arxiv.org/pdf/1802.02710
   - 价值：OCXO/VCXO 到微波频综的低相噪链路案例。
   - 对本项目用途：参考倍频、PLL、频综链路的相噪预算方法。

8. Li, Wenbing; Hao, Qiang; Du, Yuanbo; Huang, Shaoqing; Yun, Peter; Lu, Zehuang. A Simple Scheme of Low Phase Noise Microwave Synthesizers Based on the Sub-Sampling Phase Lock Loop. 2018.
   - 链接：https://arxiv.org/pdf/1810.03803
   - 价值：100MHz OCXO 锁相微波源的简洁架构。
   - 对本项目用途：参考“高稳参考源 + 锁相频综”的实现路径。

9. Li, Xiaodong et al. A Low Phase Noise Microwave Source for High Performance CPT Rb Atomic Clock. 2021.
   - 链接：https://arxiv.org/pdf/2103.02129
   - 价值：OCXO + DDS/梳状谱实现低相噪微波源。
   - 对本项目用途：参考 DDS/频综链路附加相噪和短稳指标。

10. Calosso, Claudio E.; Cardenas Olaya, A. Carolina; Rubiola, Enrico. Phase-Noise and Amplitude-Noise Measurement of DACs and DDSs. 2019.
    - 链接：https://arxiv.org/pdf/1906.04954
    - 价值：DDS/DAC 相噪与幅噪测量方法。
    - 对本项目用途：若端机内使用 DDS、DAC 或数字频率合成，该文可用于噪声验收。

**三、扩展读：分布式相参系统与新型低相噪源**

11. Merlano Duncan, Juan et al. A Remote Carrier Synchronization Technique for Coherent Distributed Remote Sensing Systems. 2020.
    - 链接：https://arxiv.org/pdf/2011.10404
    - 价值：分布式遥感系统远程载波同步。
    - 对本项目用途：参考载波级相位/频率同步机制。

12. Rashid, Mohammed; Nanzer, Jeffrey A. High Accuracy Distributed Kalman Filtering for Frequency and Phase Synchronization in Distributed Phased Arrays. 2023.
    - 链接：https://arxiv.org/pdf/2302.09351
    - 价值：高精度分布式 Kalman 同步。
    - 对本项目用途：作为端机间相位跟踪算法扩展参考。

13. Merlo, Jason M.; Wagner, Samuel; Lancaster, John; Nanzer, Jeffrey A. Real-Time High-Accuracy Digital Wireless Time, Frequency, and Phase Calibration for Coherent Distributed Antenna Arrays. 2025.
    - 链接：https://arxiv.org/pdf/2506.07267
    - 价值：实时高精度时间、频率、相位校准。
    - 对本项目用途：参考双端机调试时的同步闭环和校准流程。

14. Keskin, Musa Furkan; Wymeersch, Henk; Koivunen, Visa. Monostatic Sensing with OFDM under Phase Noise: From Mitigation to Exploitation. 2022.
    - 链接：https://arxiv.org/pdf/2205.08376
    - 价值：分析 PLL/自由振荡器相噪对延迟-多普勒估计的影响。
    - 对本项目用途：用于解释相噪如何影响雷达感知谱图和多普勒处理。

15. Gao, Renhong et al. Electro-Optically Tunable Low Phase-Noise Microwave Synthesizer in an Active Lithium Niobate Microdisk. 2022.
    - 链接：https://arxiv.org/pdf/2209.10782
    - 价值：光电低相噪微波源前沿方案。
    - 对本项目用途：不建议作为当前工程方案，但可作为“先进低相噪源”调研材料。

**四、对本项目最推荐的阅读顺序**

1. 先读 Rubiola 2005 和 NIST SP1065，建立相噪/频稳指标语言。
2. 再读 Merlo 2022、Rashid 2022、Kou 2024，建立双端机相参误差模型。
3. 然后读 Li 2018/2021 系列，学习低相噪参考到 PLL/频综的工程链路。
4. 最后读 DDS/DAC 测量和光电微波源论文，作为扩展方案储备。
