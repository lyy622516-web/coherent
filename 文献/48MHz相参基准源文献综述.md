# 48MHz 高稳定相参基准源文献综述

## 摘要

本综述围绕“用于两个端机 PLL、ADC、FPGA/逻辑时钟等模块的 48MHz 高稳定相参基准源”展开。已整理文献覆盖相位噪声理论、频率稳定度计量、低相噪振荡器与频率综合、光学/微波超低噪声参考源、分布式相参同步、雷达相位噪声影响以及 ADC/DDS/时钟分配工程资料。总体结论是：若要保证两个端机的频率同源、相位关系可复现、相参处理稳定，系统不应依赖两个独立晶振的事后频率校准，而应采用单一 48MHz 低相噪主基准源，经低附加抖动缓冲后星形分配到两个端机，并在端机内完成时钟清理、多路同步分配、SYSREF/SYNC 同步释放和固定相位差校准。

## 1. 综述范围与中心论点

本项目关注的“相参基准源”不是一般意义上的频率相同，而是要求两个端机中由该基准派生的 PLL 本振、ADC 采样时钟、FPGA 逻辑时钟和同步脉冲具有共同相位参考。对于相参处理系统，频率误差会表现为长期相位漂移，相位噪声会表现为短时相位抖动和谱扩展，启动相位不确定性则会导致多次上电后通道间相位关系不可复现。因此，48MHz 基准源的设计目标应同时包括频率稳定度、相位噪声、积分抖动、分配通道偏斜、端机间固定延迟和同步复现性。

文献链条可以概括为四层。第一层是振荡器相位噪声和频率稳定度的基础理论，Leeson 模型、Allan 方差和振荡器相位扩散理论说明了“高稳定”和“低相噪”应如何定义和测量。第二层是低相噪参考源和频率综合实现，包括 OCXO/VCXO、低相噪 PLL、DDS/DAC 噪声测量和超低相噪光学/蓝宝石参考源。第三层是分布式阵列和分布式雷达中的同步与相位校准方法，说明多端机系统即使共享频率，也仍需处理时间延迟、相位偏差和漂移估计。第四层是工程应用资料，用于把理论指标落到 ADC 时钟、JESD/SYSREF、时钟缓冲和多路分配上。

## 2. 相位噪声与频率稳定度理论

Leeson 在 Proceedings of the IEEE 发表的反馈振荡器噪声模型是相位噪声分析的经典起点。该模型表明，振荡器近载波相位噪声与谐振器 Q 值、信号功率、放大器噪声和闪烁噪声拐点密切相关。因此，对于 48MHz 基准源，选择高 Q、低噪声、低调谐灵敏度的 OCXO/VCXO，比使用普通晶振再依靠后级 PLL“修正”更可靠。后级 PLL 可以清理或转移部分噪声，但不能消除源端近载波噪声对全系统相参性的根本影响。

Allan 关于原子频率标准统计特性的论文和 NIST SP 1065 进一步给出了频率稳定度评价框架。传统频率准确度只能描述平均频偏，不能充分描述不同积分时间下的短稳、长稳和随机游走。Allan deviation、time deviation、MTIE 等指标更适合描述高稳定基准源在不同时间尺度上的漂移特征。对本项目而言，若两个端机由同一 48MHz 源驱动，源端频率漂移主要表现为公共模误差；若端机使用独立源，漂移则会转化为差分相位误差，直接破坏相参处理。

Hajimiri 和 Lee 在 IEEE Journal of Solid-State Circuits 提出的振荡器相噪一般理论，从时变相位灵敏度角度解释了电路噪声如何转化为相位扰动。Ham 和 Hajimiri 的相位扩散理论进一步说明，振荡器相位不是固定常数，而是在噪声作用下发生扩散。对工程设计的启示是，基准源不能只看标称频率，还必须控制电源噪声、器件噪声、调谐端噪声和机械/温度扰动对相位的调制。

Rubiola 系列文献则从计量角度补充了相位噪声与频率噪声的测量方法。桥式测量、双通道相关测量和短稳测试强调了一个事实：低相噪基准源的指标必须用合适仪器和合适频偏范围验证，不能只用频率计读数判断。对于 48MHz 基准源，建议至少给出 10 Hz、100 Hz、1 kHz、10 kHz、100 kHz 等频偏点相位噪声，以及指定积分带宽下的 RMS jitter。

## 3. 低相噪振荡器与频率综合实现

低相噪参考源的实现可分为“源端低噪声”和“后级低附加噪声”两部分。源端通常由 OCXO/VCXO、蓝宝石振荡器或光学参考分频实现。Hartnett 等关于低温蓝宝石谐振器振荡器的研究展示了极低相噪和极高频稳的上限能力，但其体积、功耗和复杂度通常不适合本项目级别的端机设计。Ludlow 等关于光学原子钟的综述、Diddams 等关于光学频率梳的综述，以及 Del'Haye 等 Nature 论文展示了更高层级的相干频率参考技术，但它们更适合作为先进参考源背景，而不是当前 48MHz 工程实现的首选。

对于本项目，更现实的方案是低相噪 48MHz OCXO/VCXO 加时钟清理和分配。Li 等关于低相噪微波频率综合的多篇论文给出了一条典型路径：以高稳定石英参考作为初始基准，通过 PLL、DDS、NLTL 或梳状谱结构产生更高频率信号，并在链路中控制倍频带来的 20logN 相噪恶化。其关键启示是，频率综合链路必须做相噪预算，不能只满足频率变换关系。48MHz 作为端机统一参考时，后级 PLL/VCO 的环路带宽、参考杂散、VCO 本底噪声和分频/倍频因子都应纳入预算。

Hegazi、Mazzanti 等关于低相噪 LC 振荡器和 VCO 的论文说明，端机内 PLL/VCO 也会对系统相噪产生显著影响。若 48MHz 参考进入端机后被多个 PLL 使用，参考源低噪声只是第一步；端机内 VCO、PLL 环路滤波器、电荷泵、分频器和电源隔离同样决定最终本振和采样时钟质量。Calosso 等关于 DDS/DAC 相噪和幅噪测量的工作则提醒，如果系统中使用 DDS 或高速 DAC 生成调制、同步或本振相关信号，数字频率合成链路的附加相噪也必须独立评估。

## 4. 时钟抖动、ADC 采样与端机时钟树

ADI MT-008、AN-756 和 TI 时钟抖动资料虽然属于工程应用资料而非期刊论文，但对本项目指标分配非常关键。它们给出了从相位噪声积分到时域 RMS jitter 的换算关系，以及采样时钟抖动对 ADC 信噪比和频谱纯度的影响。简言之，ADC 采样时钟的抖动会随输入信号频率升高而更严重地限制 SNR；因此，48MHz 参考源以及端机内由其派生的采样时钟，必须从目标 ADC 输入频率和动态范围反推 jitter 指标。

HMC7044、LMK04828、ADCLK948 等资料提供了端机内时钟树实现参考。它们共同支持一种工程结论：不宜把一颗 48MHz 晶振直接无缓冲地分发给所有 PLL、ADC 和 FPGA，而应采用“入口参考 - 时钟清理/抖动衰减 - 多路低偏斜输出 - SYSREF/SYNC 同步”的分层结构。对于两个端机，48MHz 主基准应星形分配，端机内部再由低抖动时钟芯片产生 PLL 参考、ADC 时钟、逻辑时钟和同步脉冲。这样可以降低负载牵引、通道串扰和不确定启动相位。

## 5. 分布式相参同步与双端机相位一致性

Nanzer 团队及相关分布式阵列文献对本项目有直接启发。Merlo 等的皮秒级时间同步研究说明，分布式阵列要获得相干增益，必须同时处理时间同步、频率同步和相位同步。Rashid 和 Nanzer 的频率/相位同步研究则进一步将频率漂移和相位误差建模，并使用共识平均和 Kalman 滤波进行估计。对两个端机而言，即使采用同一 48MHz 源，线缆长度、输入缓冲器、PLL 锁定过程和 ADC 采样路径仍会引入固定时延和固定相位差，因此系统必须设计同步释放和固定相位校准流程。

分布式相参文献也说明，同步问题不能被简化为“两个端机频率相同”。频率相同只保证相位差不快速线性发散，却不能保证启动相位一致、通道延迟一致或长期温漂一致。实际系统应在 OCXO 预热稳定后，让两个端机的时钟芯片锁定同一外部参考，然后统一释放 PLL/ADC/FPGA 复位，并发送同步脉冲或 SYSREF。随后通过已知测试信号测量两个端机固定相位偏差，并在数字域保存补偿值。

Kou 等关于分布式 PMCW 雷达网络中相位噪声的研究，从应用层说明了相位噪声相关性的重要性。当多个节点的相位噪声不相关时，Range-Doppler 图会受到不同方式的扩展和干扰；当参考噪声具有公共源时，一部分误差表现为公共模项，更容易通过系统建模和校准处理。因此，本项目采用单一 48MHz 基准源的优势不仅是频率一致，更是把关键相位扰动转化为公共参考下的可建模误差。

## 6. 雷达/感知系统中的相位噪声影响

OFDM 感知和 PMCW 雷达相位噪声文献表明，相位噪声会在延迟-多普勒处理、目标谱峰、杂散和旁瓣上产生可见影响。Keskin 等讨论了 OFDM 感知中 PLL 或自由振荡器相噪对估计过程的影响，说明相位噪声不只是本振指标问题，而会进入最终感知图和参数估计误差。对于相干增强或多端机协同系统，这意味着基准源相噪、端机 PLL 相噪、采样时钟抖动和端机间相位漂移都会共同影响相参积累效果。

因此，48MHz 基准源设计应服务于系统级指标，而不是孤立追求某个器件指标。若目标是两个端机相参工作，测试应覆盖多次冷启动相位复现性、端机间固定相位差分布、温度变化下相位差漂移、电源扰动下相位噪声变化、端机插拔或掉电对另一端机参考输出的影响，以及 ADC 采样时钟 jitter 对实际信号频谱的影响。

## 7. 对 48MHz 高稳定相参基准源的工程启示

综合上述文献，本项目应采用单一同源参考架构。主基准源建议选用低相噪 48MHz OCXO 或窄调谐 VCXO/OCXO，并配置低噪声 LDO、滤波、屏蔽和温控状态监测。参考输出不应直接驱动两端机，而应先经低附加抖动缓冲或扇出器，再以星形拓扑分别送入端机 A 和端机 B。两路输出应保持独立匹配和隔离，避免端机负载变化牵引主基准。

端机内建议配置时钟清理/分配芯片。48MHz 入口参考进入端机后，先完成锁定和抖动清理，再派生 PLL 参考、ADC 采样时钟、FPGA 逻辑时钟和 SYSREF/SYNC。若 ADC 或高速串行接口需要确定性延迟，应保证 SYSREF/SYNC 与采样时钟来自同一时钟树。若系统只用同频参考而没有同步释放和相位校准，则仍会存在随机启动相位和通道固定相位差，不足以支撑严格相参。

测试方案应分为源端、分配端、端机端和系统端四级。源端测试包括频率准确度、预热漂移、温漂、相位噪声和积分 jitter。分配端测试包括两路输出幅度、相位差、隔离度和负载牵引。端机端测试包括 PLL 锁定状态、ADC 采样时钟 jitter、SYSREF/SYNC 时序和多路输出偏斜。系统端测试包括两端机冷启动相位复现性、温度/电源扰动下相位差漂移、已知信号相参合成或相参处理效果。

## 8. 研究空白与本项目定位

已有文献分别解决了相噪理论、频稳计量、低相噪源、分布式同步和雷达相噪影响问题，但它们通常不直接给出一个“48MHz 双端机相参基准源”的完整工程闭环。本项目的价值在于把这些分散结论落到具体实现：以 48MHz 作为统一外部参考，采用星形分配和端机内时钟清理，结合 SYSREF/SYNC 同步释放和数字相位补偿，形成可加工、可测试、可复现的相参基准源方案。

需要进一步补充的资料包括：所选 48MHz OCXO/VCXO 的实测相位噪声曲线、端机时钟芯片型号和输出配置、两端机线缆长度与端接方式、PLL/ADC 目标频率和 jitter 预算、以及系统级相位误差容限。缺少这些实测或器件级资料时，综述只能给出设计原则，不能替代最终指标表和验收规范。

## 9. 建议引用文献

[1] D. B. Leeson, “A Simple Model of Feedback Oscillator Noise Spectrum,” Proceedings of the IEEE, 1966.

[2] D. W. Allan, “Statistics of Atomic Frequency Standards,” Proceedings of the IEEE, 1966.

[3] A. Hajimiri and T. H. Lee, “A General Theory of Phase Noise in Electrical Oscillators,” IEEE Journal of Solid-State Circuits, 1998.

[4] D. Ham and A. Hajimiri, “Virtual Damping and Einstein Relation in Oscillators,” IEEE Journal of Solid-State Circuits, 2003.

[5] E. Hegazi, H. Sjoland, and A. A. Abidi, “A Filtering Technique to Lower LC Oscillator Phase Noise,” IEEE Journal of Solid-State Circuits, 2001.

[6] A. Mazzanti and P. Andreani, “Class-C Harmonic CMOS VCOs, With a General Result on Phase Noise,” IEEE Journal of Solid-State Circuits, 2008.

[7] E. Rubiola, “The Leeson Effect: Phase Noise in Quasilinear Oscillators,” arXiv, 2005.

[8] E. Rubiola et al., “Phase and Frequency Noise Metrology,” arXiv, 2008.

[9] W. J. Riley, Handbook of Frequency Stability Analysis, NIST SP 1065, 2008.

[10] F. Sthal et al., “Advanced Bridge Instrument for the Measurement of the Phase Noise and of the Short-Term Frequency Stability of Ultra-Stable Quartz Resonators,” arXiv, 2007.

[11] J. G. Hartnett, N. R. Nand, and C. Lu, “Ultra-Low-Phase-Noise Cryocooled Microwave Dielectric-Sapphire-Resonator Oscillators with 1 x 10^-16 Frequency Instability,” Applied Physics Letters, 2012.

[12] A. D. Ludlow et al., “Optical Atomic Clocks,” Reviews of Modern Physics, 2015.

[13] S. A. Diddams, K. Vahala, and T. Udem, “Optical Frequency Combs: Coherently Uniting the Electromagnetic Spectrum,” Science, 2020.

[14] P. Del'Haye et al., “Optical Frequency Comb Generation from a Monolithic Microresonator,” Nature, 2007.

[15] F. Quinlan et al., “Ultralow Phase Noise Microwave Generation with an Er:Fiber-Based Optical Frequency Divider,” Optics Letters, 2011.

[16] W. Li et al., “A Low Phase Noise Microwave Frequency Synthesizer Based on Parameters Optimized NLTL for Cs Fountain Clock,” arXiv, 2018.

[17] W. Li et al., “A Simple Scheme of Low Phase Noise Microwave Synthesizers Based on the Sub-Sampling Phase Lock Loop,” arXiv, 2018.

[18] X. Li et al., “A Low Phase Noise Microwave Source for High Performance CPT Rb Atomic Clock,” arXiv, 2021.

[19] C. E. Calosso et al., “Phase-Noise and Amplitude-Noise Measurement of DACs and DDSs,” arXiv, 2019.

[20] J. M. Merlo, S. R. Mghabghab, and J. A. Nanzer, “Wireless Picosecond Time Synchronization for Distributed Antenna Arrays,” arXiv, 2022.

[21] M. Rashid and J. A. Nanzer, “Frequency and Phase Synchronization in Distributed Antenna Arrays Based on Consensus Averaging and Kalman Filtering,” arXiv, 2022.

[22] M. Rashid and J. A. Nanzer, “High Accuracy Distributed Kalman Filtering for Frequency and Phase Synchronization in Distributed Phased Arrays,” arXiv, 2023.

[23] J. Merlano Duncan et al., “A Remote Carrier Synchronization Technique for Coherent Distributed Remote Sensing Systems,” arXiv, 2020.

[24] N. Shandi et al., “Decentralized Picosecond Synchronization for Distributed Wireless Systems,” arXiv, 2024.

[25] J. M. Merlo et al., “Real-Time High-Accuracy Digital Wireless Time, Frequency, and Phase Calibration for Coherent Distributed Antenna Arrays,” arXiv, 2025.

[26] J. Kou et al., “Distributed PMCW Radar Network in Presence of Phase Noise,” arXiv, 2024.

[27] M. F. Keskin, H. Wymeersch, and V. Koivunen, “Monostatic Sensing with OFDM under Phase Noise: From Mitigation to Exploitation,” arXiv, 2022.

[28] H. Ouassal, M. Yan, and J. A. Nanzer, “Decentralized Frequency Alignment for Collaborative Beamforming in Distributed Phased Arrays,” arXiv, 2019.

[29] R. Gao et al., “Electro-Optically Tunable Low Phase-Noise Microwave Synthesizer in an Active Lithium Niobate Microdisk,” arXiv, 2022.

[30] Analog Devices, MT-008: Converting Oscillator Phase Noise to Time Jitter, 2008.

[31] Analog Devices, AN-756: Sampled Systems and the Effects of Clock Phase Noise and Jitter, 2004.

[32] Texas Instruments, Clock Jitter Analyzed in the Time Domain, Part 1, 2010.

[33] Analog Devices, HMC7044 data sheet.

[34] Texas Instruments, LMK04828 data sheet.

[35] Analog Devices, ADCLK948 data sheet.

## 10. 写入技术方案时可直接采用的表述

已有研究表明，振荡器相位噪声和频率稳定度决定了相参系统的公共时间与相位基准质量；当多个端机采用独立参考源时，即使标称频率相同，也会因独立频漂、随机启动相位和非相关相位噪声导致端机间相位关系不可复现。结合低相噪振荡器理论、频率稳定度计量方法和分布式阵列同步研究，本项目宜采用单一 48MHz 低相噪 OCXO/VCXO 作为主基准，经低附加抖动缓冲后星形分配至两个端机，并在端机内通过时钟清理芯片统一派生 PLL 参考、ADC 采样时钟、FPGA 时钟和 SYSREF/SYNC。该架构能够将端机间的主要频率误差转化为公共模参考误差，并通过同步释放和固定相位校准抑制启动相位不确定性，从而为后续相参处理和相位一致性控制提供可测、可校准的时钟基础。
