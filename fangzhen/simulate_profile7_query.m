function result = simulate_profile7_query(makePlots)
% SIMULATE_PROFILE7_QUERY 生成 PIE 包络及 922.5 MHz DSB-ASK 射频波形。
% MATLAB R2016a 兼容。运行：result = simulate_profile7_query;
% 仅计算与自检：result = simulate_profile7_query(false);
% 源码依据：muti_BS/source/radio/rftc_profile_7.c。
% RTcal 按 0x11558 = 70000 ns，原注释 62500 ns 不一致。
% 本模型按软件描述参数构造理想包络，不声称复现芯片滤波/实测波形。
if nargin < 1
    makePlots = true;
end

%% 参数
p.Fs = 20e6;                    % 包络显示采样率
p.fc = 922.5e6;                 % 实际模拟的射频载波频率
p.FsRF = 10e9;                 % 射频采样率，每个载波周期约10.84个点
p.phase = 0;                   % 载波初相，单位弧度
p.Tari = 25e-6;
p.PW = 12.5e-6;
p.delimiter = 12.5e-6;          % Gen2 标称值
p.RTcal = hex2dec('11558') * 1e-9;
p.TRcal = hex2dec('208D5') * 1e-9;
p.high = 1;
p.low = 0;                     % 默认0/1幅度门控；设0.1可模拟非零低幅度
p.cwBefore = 100e-6;           % 仅为显示方便选择
p.cwAfter = 100e-6;

% profile 7：DIVIDERATIO=3 -> DR位=1、TRext=1；MILLERNUM=2 -> Miller4。
p.DRbit = 1;
p.Mcode = 2;
p.TRext = 1;
% 下列参数为固定示例，可按实际盘存状态修改。
p.Sel = 0;
p.Session = 0;
p.Target = 0;
p.Q = 4;

%% 构造前17位，按固件 crc5() 算法追加5位CRC
payload = [1 0 0 0, p.DRbit, toBits(p.Mcode,2), p.TRext, ...
    toBits(p.Sel,2), toBits(p.Session,2), p.Target, toBits(p.Q,4)];
assert(numel(payload) == 17 && all(payload == 0 | payload == 1));
crcBits = queryCRC5(payload);
queryBits = [payload crcBits];
paddedBits = [queryBits 0 0];
bytes = reshape(paddedBits,8,3).' * (2.^(7:-1:0)).';

%% 分段构造：delimiter低幅度，其他PIE符号先高后低
T0 = p.Tari;
T1 = p.RTcal - p.Tari;
assert(p.low >= 0 && p.low < p.high);
assert(p.PW > 0 && p.PW < min([T0 T1 p.RTcal p.TRcal]));
symbolDurations = T0 + queryBits * (T1-T0);

% 每个元素对应一个恒幅段，累积时间量化避免逐段舍入误差积累。
durations = [p.cwBefore p.delimiter];
levels = [p.high p.low];
for T = [p.Tari p.RTcal p.TRcal symbolDurations]
    durations = [durations T-p.PW p.PW]; %#ok<AGROW>
    levels = [levels p.high p.low]; %#ok<AGROW>
end
durations = [durations p.cwAfter];
levels = [levels p.high];
edges = round([0 cumsum(durations)] * p.Fs);
assert(all(diff(edges) > 0), '采样率不足以表示所有波形段。');
envelope = zeros(1,edges(end));
for k = 1:numel(levels)
    envelope(edges(k)+1:edges(k+1)) = levels(k);
end
t = (0:numel(envelope)-1) / p.Fs;

preambleEdges = p.cwBefore + [0 cumsum([p.delimiter p.Tari p.RTcal p.TRcal])];
queryStart = preambleEdges(end);
queryEdges = queryStart + [0 cumsum(symbolDurations)];
Tpreamble = sum([p.delimiter p.Tari p.RTcal p.TRcal]);
Tquery = sum(symbolDurations);

%% 在独立高采样率时间轴生成射频，不能用20 MHz采样922.5 MHz载波
% 逻辑Query位先经过PIE编码形成幅度门控，再乘正弦载波。
% s(t) = A_PIE(t) * cos(2*pi*fc*t + phase)
assert(p.FsRF >= 8*p.fc, '射频采样率至少设置为载波频率的8倍。');
rfEdges = round([0 cumsum(durations)] * p.FsRF);
tRF = (0:rfEdges(end)-1) / p.FsRF;
rf = zeros(size(tRF));
for k = 1:numel(levels)
    idx = rfEdges(k)+1:rfEdges(k+1);
    rf(idx) = levels(k) * cos(2*pi*p.fc*tRF(idx) + p.phase);
end

%% 自检与输出
assert(numel(queryBits) == 22);
assert(abs(Tquery - (sum(queryBits==0)*T0 + sum(queryBits==1)*T1)) < 1e-12);
assert(abs(numel(envelope)/p.Fs - sum(durations)) <= 0.5/p.Fs + 1e-12);
assert(all(envelope == p.high | envelope == p.low));
fprintf('Query 22 bits: %s\n', char(queryBits+'0'));
fprintf('CRC5: %s\n', char(crcBits+'0'));
fprintf('Stored bytes: %02X %02X %02X (last 2 padding bits not sent)\n', bytes);
fprintf('Data-0 = %.3f us; Data-1 = %.3f us\n', T0*1e6,T1*1e6);
fprintf('Preamble = %.3f us; Query = %.3f us; Frame = %.3f us\n', ...
    Tpreamble*1e6,Tquery*1e6,(Tpreamble+Tquery)*1e6);
fprintf('Fs = %.1f MHz; boundary quantization <= %.1f ns\n', ...
    p.Fs/1e6,0.5/p.Fs*1e9);

result.parameters = p;
result.queryBits = queryBits;
result.crcBits = crcBits;
result.bytes = bytes;
result.t = t;
result.envelope = envelope;
result.complexEnvelope = complex(envelope,zeros(size(envelope)));
result.preambleEdges = preambleEdges; % 理想边界，单位秒
result.queryEdges = queryEdges;
result.preambleDuration = Tpreamble;
result.queryDuration = Tquery;
result.frameDuration = Tpreamble + Tquery; % 不含前后显示用CW
result.tRF = tRF;              % 秒，完整高采样率射频时间轴
result.rf = rf;                % 已乘922.5 MHz载波的完整调制信号
result.figure = [];
result.rfFigure = [];

%% 三幅图：全帧、前导、22位PIE波形
if makePlots
    f = figure('Color','w','Name','Profile 7 Query PIE envelope', ...
        'Position',[80 80 1350 820]);
    result.figure = f;
    subplot(3,1,1);
    drawEnvelope(t,envelope,p);
    title('Profile 7: ideal PIE / DSB-ASK envelope (not measured RF)');
    xlim([0 numel(envelope)/p.Fs]*1e6);
    markEdges([preambleEdges(1) queryStart queryEdges(end)],p);
    text(mean([preambleEdges(1) queryStart])*1e6,1.13,'Preamble', ...
        'HorizontalAlignment','center');
    text(mean([queryStart queryEdges(end)])*1e6,1.13,'22-bit Query', ...
        'HorizontalAlignment','center');

    subplot(3,1,2);
    drawEnvelope(t,envelope,p);
    title('Preamble: delimiter / data-0 / RTcal / TRcal');
    xlim([preambleEdges(1)-10e-6 queryStart+10e-6]*1e6);
    markEdges(preambleEdges,p);
    names = {'Delimiter','Data-0','RTcal','TRcal'};
    for k = 1:4
        text(mean(preambleEdges(k:k+1))*1e6,1.12,names{k}, ...
            'HorizontalAlignment','center','FontSize',9);
    end

    subplot(3,1,3);
    drawEnvelope(t,envelope,p);
    title(['Query bits: ' char(queryBits+'0')]);
    xlim([queryStart-5e-6 queryEdges(end)+5e-6]*1e6);
    markEdges(queryEdges,p);
    for k = 1:22
        text(mean(queryEdges(k:k+1))*1e6,1.10,num2str(queryBits(k)), ...
            'HorizontalAlignment','center');
    end

    % 全帧内载波太密，使用每小段的真实极值显示，不做载波抽点降采样。
    rfFig = figure('Color','w','Name','922.5 MHz modulated RF', ...
        'Position',[100 100 1350 650]);
    result.rfFigure = rfFig;
    subplot(2,1,1);
    binEdges = round(linspace(0,numel(rf),2001));
    lo = zeros(1,2000); hi = lo; tc = lo;
    for j = 1:2000
        idx = binEdges(j)+1:binEdges(j+1);
        lo(j) = min(rf(idx)); hi(j) = max(rf(idx));
        tc(j) = mean([tRF(idx(1)) tRF(idx(end))]);
    end
    plot(tc*1e6,hi,'b',tc*1e6,lo,'b');
    grid on; xlabel('Time (us)'); ylabel('RF amplitude');
    title('922.5 MHz RF: full-frame min/max display');
    ylim([-1.2 1.2]*p.high);

    % 放大第一个Query符号的下降沿，直接显示原始射频采样点。
    edgeTime = queryStart + symbolDurations(1) - p.PW;
    center = round(edgeTime*p.FsRF);
    idx = max(1,center-round(40e-9*p.FsRF)): ...
          min(numel(rf),center+round(40e-9*p.FsRF));
    subplot(2,1,2);
    plot((tRF(idx)-edgeTime)*1e9,rf(idx),'b.-');
    grid on; xlabel('Time relative to first Query falling edge (ns)');
    ylabel('RF amplitude'); ylim([-1.2 1.2]*p.high);
    title('Actual RF samples: carrier multiplied by PIE amplitude gate');
end
end

function b = toBits(v,n)
assert(isscalar(v) && v>=0 && v<2^n && v==floor(v));
b = bitget(uint32(v),n:-1:1);
b = double(b);
end

function b = queryCRC5(bits)
% 与固件初值0x09、反馈异或0x09、MSB优先一致。
c = uint8(9);
for k = 1:numel(bits)
    feedback = bitxor(bitget(c,5),uint8(bits(k)));
    c = bitand(bitshift(c,1),uint8(31));
    if feedback
        c = bitxor(c,uint8(9));
    end
end
b = toBits(double(c),5);
end

function drawEnvelope(t,a,p)
% 补上末端点，清晰显示最后一个采样区间。
stairs([t t(end)+1/p.Fs]*1e6,[a a(end)],'b','LineWidth',1.1);
hold on;
grid on;
ylim([-0.08 1.3]*p.high);
xlabel('Time (us)');
ylabel('Normalized amplitude');
end

function markEdges(edges,p)
for k = 1:numel(edges)
    line([edges(k) edges(k)]*1e6,[0 1.04*p.high], ...
        'Color',[0.65 0.65 0.65],'LineStyle',':');
end
end
