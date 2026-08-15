**48MHz 相参基准源补充文献清单**

**一、相位噪声、频率稳定度与测量**

1. Rubiola, The Leeson Effect: Phase Noise in Quasilinear Oscillators
   - https://arxiv.org/pdf/physics/0502143
   - 用途：解释振荡器相噪机理、Leeson 模型、低相噪设计边界。

2. Rubiola et al., Phase and Frequency Noise Metrology
   - https://arxiv.org/pdf/0812.0180
   - 用途：相噪、频稳、桥式测量、相关测量等计量方法综述。

3. Riley, Handbook of Frequency Stability Analysis, NIST SP 1065
   - https://nvlpubs.nist.gov/nistpubs/Legacy/SP/nistspecialpublication1065.pdf
   - 用途：Allan deviation、TDEV、MTIE、积分相位抖动等指标定义与分析。

4. Sthal et al., Advanced Bridge Instrument for Ultra-Stable Quartz Resonators
   - https://arxiv.org/pdf/0706.1858
   - 用途：超稳石英谐振器相噪与短稳测量，适合制定 OCXO 验收测试。

5. Calosso et al., Phase-Noise and Amplitude-Noise Measurement of DACs and DDSs
   - https://arxiv.org/pdf/1906.04954
   - 用途：若端机采用 DDS/DAC 产生本振、调制或同步信号，可评估其附加噪声。

**二、低相噪频率综合与高稳基准源案例**

6. Li et al., Low Phase Noise Microwave Frequency Synthesizer Based on Optimized NLTL
   - https://arxiv.org/pdf/1802.02710
   - 用途：OCXO/VCXO 到微波频综的相噪预算和倍频链路案例。

7. Hartnett et al., Cryocooled Microwave Dielectric-Sapphire-Resonator Oscillators
   - https://arxiv.org/pdf/1202.2206
   - 用途：超低相噪/超高稳基准源上限参考，用于性能层级对比。

**三、双端机/分布式相参同步**

8. Merlano Duncan et al., Remote Carrier Synchronization for Coherent Distributed Remote Sensing Systems
   - https://arxiv.org/pdf/2011.10404
   - 用途：分布式相参系统载波同步、相噪、多普勒场景分析。

9. Merlo et al., Wireless Picosecond Time Synchronization for Distributed Antenna Arrays
   - https://arxiv.org/pdf/2206.08457
   - 用途：皮秒级双向时间传递，支撑端机间同步精度分析。

10. Rashid and Nanzer, Distributed Kalman Filtering for Frequency and Phase Synchronization
    - https://arxiv.org/pdf/2302.09351
    - 用途：端机间频率/相位同步跟踪与数字域补偿算法参考。

11. Shandi et al., Decentralized Picosecond Synchronization for Distributed Wireless Systems
    - https://arxiv.org/pdf/2405.18384
    - 用途：多节点相参系统去中心化同步扩展参考。

12. Merlo et al., Real-Time Digital Wireless Time, Frequency, and Phase Calibration
    - https://arxiv.org/pdf/2506.07267
    - 用途：实时高精度时间、频率、相位校准流程，适合双端机相参调试方案。
