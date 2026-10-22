function out = simulate_two_reader_waveform(makePlots)
% 双读写器前导+Query波形，MATLAB R2016a兼容。
% 运行：out = simulate_two_reader_waveform;
% 显示共同本振下变频后的实部，实际RF频率与本振分别为922.125和922.5 MHz。
% 模型采用理想复数混频并归一化增益，避免直接采样约1 GHz载波造成巨量数据。
% 修改下面参数可控制第二路包络时延、载波频差、初相及幅度。
if nargin < 1, makePlots = true; end

%% 可调参数（时间单位s，频率单位Hz，相位单位rad）
p.totalTime = [];              % 自动显示帧前CW+两路完整Query+帧后CW；也可填秒数
p.cwBefore = 400e-6;           % 最早一路Query前显示400us，便于观察拍频
p.cwAfter = 100e-6;            % 仅totalTime=[]时生效：最后一路帧后保留100us
p.rfWindow = 500e-9;           % 真正RF局部窗口：200ns；例如500e-9或1e-6
p.beatCycles = 4;              % 默认观察4个CW拍频周期
p.beatWindow = [];            % []按周期数计算；也可手动指定窗口（秒）
p.FsBeat = 5e6;               % CW复包络采样率；高频差时自动保证每周期至少64点
p.delay2 = 10000e-9;                 % 第二路Query相对第一路的发射时延：正值晚发，负值早发
% 例如p.delay2=20e-6表示第二路晚20us；只移动命令包络，连续载波相位另设。
p.fc1 = 922.125e6;             % Reader 1射频载波，例如922.125e6表示922.125MHz
p.fc2 = 922.125e6;             % Reader 2射频载波，可与第一路不同
p.fLO = 922.5e6;               % 两路共用的接收本振
p.Fs = 100e6;                  % 下变频采样率100MHz，较原20MHz加密5倍；不能直接用于RF采样
p.amplitude1 = 1;              % 归一化电压，并非实测电压
p.amplitude2 = 1;
p.phase1 = 0;                  % 相对于公共本振的相位，单位rad
p.phase2 = 0;
p.modDepth = 0.90;             % Gen2调制深度(A-B)/A：0.90表示90%，不是填90
p.low = 1-p.modDepth;          % 低/高包络幅度比B/A=0.1；自动计算，不单独修改
% 此处为仿真假设而非FM13实测；90%深度的低态功率为高态的1%。
%% 协议与包络参数（不随总显示时长伸缩）
p.Tari = 25e-6;
p.riseTime = 0.3*p.Tari;       % 用户假设：包络10%到90%的上升时间
p.fallTime = 0.3*p.Tari;       % 用户假设：包络90%到10%的下降时间
% Gen2表6.5规定上限0.33Tari，并非强制等于0.3Tari；非芯片实测值。
% 三次平滑过渡s(u)=3u^2-2u^3，10%-90%占完整过渡的以下比例。
edgeFraction = 2*sin(asin(0.8)/3);
p.riseSpan = p.riseTime/edgeFraction;
p.fallSpan = p.fallTime/edgeFraction;
p.PW = 12.5e-6;
p.RTcal = 70000e-9;            % profile7的0x11558，原注释62500 ns不一致
p.TRcal = 133333e-9;
p.DR = 64/3;
p.M = 4;                      % Miller4：标签回传编码，不是Query编码
p.BLF = p.DR/p.TRcal;          % 约160 kHz；由Query前导的TRcal传达
p.tagBitRate = p.BLF/p.M;      % 约40 kbit/s；本文件不生成标签回传波形
p.delimiter = 12.5e-6;
% profile7: DR=64/3，Miller4，TRext=1；示例Sel=00、S0、A、Q=4。
query = '1000110100000010001010' - '0';

assert(p.Fs > 2*max(abs([p.fc1 p.fc2]-p.fLO)));
assert(isfinite(p.Fs) && p.Fs > 0);
assert(all(isfinite([p.fc1 p.fc2 p.fLO p.phase1 p.phase2])));
assert(all(isfinite([p.amplitude1 p.amplitude2])) && ...
    min(p.amplitude1,p.amplitude2) >= 0);
assert(isscalar(p.delay2) && isfinite(p.delay2));
assert(p.cwBefore >= 0 && p.cwAfter >= 0);
assert(isempty(p.totalTime) || ...
    (isscalar(p.totalTime) && isfinite(p.totalTime) && p.totalTime > 0));
assert(p.riseTime >= 0 && p.fallTime >= 0);
assert(max(p.riseTime,p.fallTime) <= 0.33*p.Tari);
assert(isscalar(p.modDepth) && isfinite(p.modDepth) && ...
    p.modDepth >= 0 && p.modDepth <= 1, 'modDepth must be between 0 and 1.');
Tbits = p.Tari + query*(p.RTcal-2*p.Tari);
Tsymbols = [p.Tari p.RTcal p.TRcal Tbits];
% 分段恒幅定义：delimiter为低，每个PIE符号先高后低。
durations = p.delimiter;
levels = p.low;
for T = Tsymbols
    durations = [durations T-p.PW p.PW]; %#ok<AGROW>
    levels = [levels 1 p.low]; %#ok<AGROW>
end
frameEnd = sum(durations);
% 相邻完整过渡不重叠，保留设定高低平台；PW仍按50%交点定义。
assert((p.riseSpan+p.fallSpan)/2 <= min(durations));
eventTimes = [0 cumsum(durations)];
eventLevels = [levels 1];       % 帧后恢复CW
assert(numel(eventTimes)==numel(eventLevels));
tStart = min(0,p.delay2)-p.cwBefore;
if isempty(p.totalTime)
    tEnd = frameEnd + max(0,p.delay2) + p.cwAfter;
else
    tEnd = tStart + p.totalTime;
end
if tEnd < frameEnd + max(0,p.delay2)
    warning('Display window truncates a Query frame. Increase p.totalTime or set it to [].');
end
% 防止误填时间/采样率导致内存暴涨；更长时间可先降低下变频采样率。
sampleCount = floor((tEnd-tStart)*p.Fs)+1;
assert(sampleCount >= 2 && sampleCount <= 5e6, ...
    'Sample count must be between 2 and 5e6. Adjust totalTime or Fs.');
t = tStart + (0:sampleCount-1)/p.Fs;
env = @(tt) gateEnvelope(tt,eventTimes,eventLevels,p.riseSpan,p.fallSpan);
a1 = p.amplitude1*env(t);
a2 = p.amplitude2*env(t-p.delay2);

% 等效于解析RF信号乘exp(-j*2*pi*fLO*t)，保留复数I/Q。
z1 = a1 .* exp(1i*(2*pi*(p.fc1-p.fLO)*t+p.phase1));
z2 = a2 .* exp(1i*(2*pi*(p.fc2-p.fLO)*t+p.phase2));
y1 = real(z1);
y2 = real(z2);
ySum = real(z1+z2);

% 完整帧统计独立于显示时间；边界额外入列，避免漏掉端点。
analysisStart = min(0,p.delay2);
analysisEnd = frameEnd+max(0,p.delay2);
nAnalysis = ceil((analysisEnd-analysisStart)*p.Fs)+1;
assert(nAnalysis <= 5e6, 'Full-frame analysis exceeds 5e6 samples. Reduce Fs or delay.');
ta = analysisStart+(0:nAnalysis-1)/p.Fs;
ta = unique([ta(ta<=analysisEnd) 0 frameEnd p.delay2 frameEnd+p.delay2 analysisEnd]);
za1 = p.amplitude1*env(ta).*exp(1i*(2*pi*(p.fc1-p.fLO)*ta+p.phase1));
za2 = p.amplitude2*env(ta-p.delay2).*exp(1i*(2*pi*(p.fc2-p.fLO)*ta+p.phase2));
ea = {abs(za1),abs(za2),abs(za1+za2)};
displayEnvelopes = {abs(z1),abs(z2),abs(z1+z2)};
masks = {ta>=0 & ta<=frameEnd, ta>=p.delay2 & ta<=frameEnd+p.delay2, true(size(ta))};
stats = repmat(struct('maximum',0,'minimum',0,'delta',0,'depth',NaN,'valid',false),1,3);
for k=1:3
    v = ea{k}(masks{k});
    stats(k).maximum = max(v); stats(k).minimum = min(v);
    stats(k).delta = max(v)-min(v);
    stats(k).valid = max(v)>1e-12*max(p.amplitude1+p.amplitude2,realmin);
    if stats(k).valid, stats(k).depth = stats(k).delta/stats(k).maximum; end
end
symbolNames = [{'Data-0','RTcal','TRcal'}, ...
    arrayfun(@(n) sprintf('Q%d=%d',n,query(n)),1:numel(query),'UniformOutput',false)];
symbolStart = p.delimiter+[0 cumsum(Tsymbols(1:end-1))];
symbolEnd = symbolStart+Tsymbols;

out.parameters = p;
out.queryBits = query;
out.t = t;
out.envelope1 = a1;
out.envelope2 = a2;
out.iq1 = z1;
out.iq2 = z2;
out.reader1 = y1;
out.reader2 = y2;
out.sum = ySum;
out.rfEnvelope1 = displayEnvelopes{1};
out.rfEnvelope2 = displayEnvelopes{2};
out.rfEnvelopeSum = displayEnvelopes{3};
out.analysisTime = ta;
out.analysisEnvelopes = ea;
out.analysisWindows = [0 frameEnd; p.delay2 frameEnd+p.delay2; analysisStart analysisEnd];
out.envelopeStats = stats;
prefixes = {'reader1','reader2','sum'};
for k=1:3
    out.([prefixes{k} 'Max']) = stats(k).maximum;
    out.([prefixes{k} 'Min']) = stats(k).minimum;
    out.([prefixes{k} 'Delta']) = stats(k).delta;
    out.([prefixes{k} 'ModDepth']) = stats(k).depth;
end
out.symbolNames = symbolNames; out.symbolDurations = Tsymbols;
out.symbolStart = symbolStart; out.symbolEnd = symbolEnd;
out.delimiterInterval = [0 p.delimiter];
out.frameDuration = frameEnd;
out.displayWindow = [tStart tEnd];
out.data0Duration = p.Tari;
out.data1Duration = p.RTcal-p.Tari;
% 单独核验10%-90%时间定义，防止把完整过渡宽度误写成riseTime。
if p.riseTime > 0
    checkRise = gateEnvelope([-p.riseTime/2 p.riseTime/2], ...
        [-1 0],[p.low 1],p.riseSpan,p.fallSpan);
    assert(max(abs(checkRise-(p.low+p.modDepth*[0.1 0.9]))) < 1e-10);
end
if p.fallTime > 0
    checkFall = gateEnvelope([-p.fallTime/2 p.fallTime/2], ...
        0,p.low,p.riseSpan,p.fallSpan);
    assert(max(abs(checkFall-(p.low+p.modDepth*[0.9 0.1]))) < 1e-10);
end
% 真正的RF函数：需要局部RF波形时，用足够高采样率传入时间数组。
out.rf1 = @(tt) p.amplitude1*env(tt).*cos(2*pi*p.fc1*tt+p.phase1);
out.rf2 = @(tt) p.amplitude2*env(tt-p.delay2).*cos(2*pi*p.fc2*tt+p.phase2);
out.lo = @(tt) cos(2*pi*p.fLO*tt);
out.figure = [];
out.rfFigure = []; out.symbolFigure = [];
out.beatFigure = [];
out.beatFrequency = abs(p.fc2-p.fc1);
out.beatPeriod = Inf;
out.beatTime = []; out.beatEnvelope = [];
out.beatWindow = []; out.beatSampleRate = [];
assert(isscalar(p.rfWindow) && isfinite(p.rfWindow) && p.rfWindow>0);
assert(isscalar(p.beatCycles) && isfinite(p.beatCycles) && p.beatCycles>0);
assert(isscalar(p.FsBeat) && isfinite(p.FsBeat) && p.FsBeat>0);
assert(isempty(p.beatWindow) || ...
    (isscalar(p.beatWindow) && isfinite(p.beatWindow) && p.beatWindow>0));
df = p.fc2-p.fc1;
if df~=0
    out.beatPeriod=1/abs(df);
    beatWindow=p.beatWindow;
    if isempty(beatWindow), beatWindow=p.beatCycles*out.beatPeriod; end
    FsBeat=max(p.FsBeat,64*abs(df));
    nBeat=ceil(beatWindow*FsBeat);
    assert(isfinite(nBeat) && nBeat+1<=5e6, ...
        'CW beat window exceeds 5e6 points. Set a shorter p.beatWindow or reduce p.FsBeat.');
    % 独立理想CW对照；沿用绝对时间相位，窗口末端位于最早命令边沿之前。
    beatEnd=min(0,p.delay2)-max(p.riseSpan,p.fallSpan)-1e-6;
    tb=beatEnd-beatWindow+(0:nBeat)/FsBeat;
    tb=tb(tb<=beatEnd);
    zCW1=p.amplitude1*exp(1i*p.phase1)*ones(size(tb));
    zCW2=p.amplitude2*exp(1i*(2*pi*df*tb+p.phase2));
    out.beatTime=tb; out.beatEnvelope=abs(zCW1+zCW2);
    out.beatWindow=beatWindow; out.beatSampleRate=FsBeat;
    fprintf('CW beat: df=%+.3f kHz, period=%.3f us, window=%.3f us\n', ...
        df/1e3,out.beatPeriod*1e6,beatWindow*1e6);
else
    fprintf('Same RF frequency: no periodic CW beating; constant envelope = %.6g\n', ...
        abs(p.amplitude1*exp(1i*p.phase1)+p.amplitude2*exp(1i*p.phase2)));
end
assert(max(abs(ySum-(y1+y2))) < 1e-12);
fprintf('RF1 = %.6f MHz, RF2 = %.6f MHz, LO = %.6f MHz\n', ...
    p.fc1/1e6,p.fc2/1e6,p.fLO/1e6);
fprintf('Signed IF: %.3f kHz / %.3f kHz\n', ...
    (p.fc1-p.fLO)/1e3,(p.fc2-p.fLO)/1e3);
fprintf('Query: %s; full frame = %.3f us\n',char(query+'0'),frameEnd*1e6);
fprintf('Display duration = %.3f ms; Reader 2 envelope delay = %.3f us\n', ...
    (tEnd-tStart)*1e3,p.delay2*1e6);
fprintf('Tari = %.3f us; data-1 = %.3f us; BLF = %.6f kHz; Miller M = %d\n', ...
    p.Tari*1e6,out.data1Duration*1e6,p.BLF/1e3,p.M);
fprintf('Tag bitrate = %.6f kbit/s (metadata only, no tag response generated)\n', ...
    p.tagBitRate/1e3);
fprintf('Envelope rise/fall (10-90%%) = %.3f / %.3f us\n', ...
    p.riseTime*1e6,p.fallTime*1e6);
fprintf('Gen2 depth = %.1f%%; low/high amplitude = %.3f; power ratio = %.4f\n', ...
    p.modDepth*100,p.low,p.low^2);
for k=1:3
    fprintf('%s full frame: Amax=%.6g, Amin=%.6g, DeltaA=%.6g, depth=%.3f%%, valid=%d\n', ...
        prefixes{k},stats(k).maximum,stats(k).minimum,stats(k).delta,100*stats(k).depth,stats(k).valid);
end
fprintf('Delimiter: %.3f us\n',p.delimiter*1e6);
for k=1:numel(Tsymbols)
    fprintf('%s: %.3f us (generated duration)\n',symbolNames{k},Tsymbols(k)*1e6);
end

if makePlots
    f = figure('Color','w','Name','Reader 1 / Reader 2 / Sum', ...
        'Position',[40 40 1400 820]);
    out.figure = f;
    signals = {y1,y2,ySum};
    names = {'Reader 1','Reader 2','Sum'};
    axesHandles = cell(1,3);
    limit = 1.15*max(p.amplitude1+p.amplitude2,1e-3);
    noteBox(f,[.06 .935 .91 .06],sprintf(['两个读写器的前导+Query波形（下变频显示）\n' ...
        'RF1/2=%.6f / %.6f MHz；LO=%.6f MHz；IF1/2=%+.3f / %+.3f kHz（非射频周期）'], ...
        p.fc1/1e6,p.fc2/1e6,p.fLO/1e6,(p.fc1-p.fLO)/1e3,(p.fc2-p.fLO)/1e3),12);
    for k = 1:3
        ax = axes('Parent',f,'Position',[.07 .71-(k-1)*.29 .65 .17]);
        % 用cell兼容R2016a的图形句柄。
        axesHandles{k} = ax;
        h = plot(t*1e3,signals{k},'Color',[0.20 0.32 0.66],'LineWidth',0.6);
        hold on;
        he = plot(t*1e3,displayEnvelopes{k},'--','Color',[.8 .3 .1],'LineWidth',1);
        plot(t*1e3,-displayEnvelopes{k},'--','Color',[.8 .3 .1],'LineWidth',1);
        for startTime=[0 p.delay2]
            plot([startTime startTime]*1e3,[-limit limit],':k');
        end
        ylim([-limit limit]); xlim([tStart tEnd]*1e3);
        ylabel('Amplitude (norm.)');
        grid on; box on;
        set(ax,'GridLineStyle','-.','FontName','Microsoft YaHei','FontSize',10);
        legend([h he],{names{k},'正/负包络'},'Location','northeast');
        if k<=2
            amps=[p.amplitude1 p.amplitude2]; phases=[p.phase1 p.phase2];
            freqs=[p.fc1 p.fc2]; starts=[0 p.delay2];
            title(sprintf('%s：A=%.3g；初相=%.3g rad；fc=%.6f MHz；命令起点=%.3f us', ...
                names{k},amps(k),phases(k),freqs(k)/1e6,starts(k)*1e6),'FontName','Microsoft YaHei');
        else
            title(sprintf('Sum：复信号相加后取实部；第二路相对第一路时延=%+.3f us',p.delay2*1e6), ...
                'FontName','Microsoft YaHei');
        end
        if stats(k).valid, depthText=sprintf('%.2f%%',100*stats(k).depth);
        else
            depthText='未定义（无有效信号）';
        end
        depthName='调制深度';
        if k==3, depthName='合成包络变化深度'; end
        noteBox(f,[.75 .71-(k-1)*.29 .24 .18],sprintf(['完整帧统计\nAmax=%.4g；Amin=%.4g\n' ...
            '幅度差=%.4g\n%s：%s'],stats(k).maximum,stats(k).minimum,stats(k).delta,depthName,depthText),10);
    end
    xlabel('时间 (ms)','FontName','Microsoft YaHei');
    linkaxes([axesHandles{:}],'x');
    truncated='';
    if tEnd<analysisEnd, truncated='当前显示已截断；指标仍按完整帧统计。'; end
    noteBox(f,[.06 .005 .93 .07],sprintf(['虚线起点：Reader 1=0 us，Reader 2=%+.3f us；时延只移动命令包络。\n' ...
        'Sum深度包含相干叠加影响。帧外保持连续载波；延长显示时间不会重复Query。%s'],p.delay2*1e6,truncated),10);
    % 要查看与参考图相近的局部窗口，可执行：xlim([0 0.5]);
    % 完整前导+Query约0.930833 ms，不能为了显示0.5 ms而压缩协议时间。

    % 纳秒级显示真正的射频乘积，取帧前连续载波区，避免约1 GHz欠采样。
    FsRF = 20*max([p.fc1 p.fc2 p.fLO]);
    nRF=ceil(p.rfWindow*FsRF);
    assert(isfinite(nRF) && nRF+1<=1e6, ...
        'RF window exceeds 1e6 points. Use a short p.rfWindow and view the CW beat envelope instead.');
    rfEnd=min(0,p.delay2)-max(p.riseSpan,p.fallSpan)-1e-6;
    % 从窗口右端往前取样，保证整个RF局部窗都处于两路命令之前的CW区。
    tr = rfEnd-p.rfWindow + (0:nRF)/FsRF;
    r1 = out.rf1(tr); r2 = out.rf2(tr);
    out.rfDetailTime = tr;
    out.rfDetail1 = r1; out.rfDetail2 = r2;
    out.rfFigure = figure('Color','w','Name','True RF detail', ...
        'Position',[180 140 1080 640]);
    rfSignals = {r1,r2,r1+r2};
    for k = 1:3
        subplot(3,1,k);
        plot((tr-tr(1))*1e9,rfSignals{k},'Color',[0.20 0.32 0.66]);
        ylim([-limit limit]); xlim([0 p.rfWindow*1e9]);
        ylabel('Amplitude (norm.)'); grid on; box on;
        legend(names{k},'Location','northeast');
        if k==1
            title(sprintf('连续载波局部放大：RF1/2=%.6f / %.6f MHz；窗口=%.3f ns', ...
                p.fc1/1e6,p.fc2/1e6,p.rfWindow*1e9), ...
                'FontName','Microsoft YaHei');
        end
    end
    xlabel('Time relative to window start (ns)');
    if df~=0
        out.beatFigure=figure('Color','w','Name','CW Beat Envelope','Position',[100 100 1200 580]);
        ax=axes('Parent',out.beatFigure,'Position',[.08 .19 .88 .64]);
        elapsed=(out.beatTime-out.beatTime(1))*1e6;
        plot(elapsed,out.beatEnvelope,'Color',[.20 .32 .66],'LineWidth',1.6); hold on;
        xlim([0 out.beatWindow*1e6]); ylim([0 1.15*max(p.amplitude1+p.amplitude2,1e-3)]);
        grid on; box on; set(ax,'FontName','Microsoft YaHei');
        xlabel('相对窗口起点的时间 (us)'); ylabel('合成CW包络幅度');
        title(sprintf('CW拍频包络：f1=%.6f MHz，f2=%.6f MHz，频差=%+.3f kHz', ...
            p.fc1/1e6,p.fc2/1e6,df/1e3));
        noteBox(out.beatFigure,[.08 .85 .9 .1],sprintf( ...
            '拍频周期=%.3f us；窗口=%.3f us（%.2f个周期）；理论幅度范围=%.3g ~ %.3g', ...
            out.beatPeriod*1e6,out.beatWindow*1e6,out.beatWindow/out.beatPeriod, ...
            abs(p.amplitude1-p.amplitude2),p.amplitude1+p.amplitude2),12);
        noteBox(out.beatFigure,[.07 .02 .91 .12],sprintf([ ...
            '独立理想CW对照：无Query调制；命令时延不作为载波传播时延。\n' ...
            'A(t)=|A1 exp(j phi1)+A2 exp(j(2 pi df t+phi2))|；窗口从绝对时间 %.3f us 开始。'], ...
            out.beatTime(1)*1e6),10);
    end
    out.symbolFigure = drawTiming(p,env,frameEnd,symbolNames,symbolStart,symbolEnd,Tsymbols);
end
end

function noteBox(f,pos,str,fontSize)
annotation(f,'textbox',pos,'String',str,'EdgeColor','none', ...
    'FontName','Microsoft YaHei','FontSize',fontSize,'Interpreter','none', ...
    'VerticalAlignment','middle');
end

function f = drawTiming(p,env,frameEnd,names,starts,ends,Ts)
% 完整时序和局部边沿均从生成包络绘制，非接收解码测量。
f=figure('Color','w','Name','PIE包络与参数说明','Position',[30 30 1500 850]);
scale=max(p.amplitude1,1e-3);
ax=axes('Parent',f,'Position',[.07 .56 .9 .33]);
tt=linspace(0,frameEnd,ceil(frameEnd*p.Fs)+1);
plot(tt*1e6,p.amplitude1*env(tt),'Color',[.20 .32 .66],'LineWidth',1.2); hold on;
allStarts=[0 starts]; allEnds=[p.delimiter ends];
allNames=[{'Delimiter'} names]; allTimes=[p.delimiter Ts];
for k=1:numel(allStarts)
    x=allStarts(k)*1e6;
    plot([x x],[0 1.1*scale],':','Color',[.55 .55 .55]);
    text((allStarts(k)+allEnds(k))*.5e6,1.15*scale, ...
        sprintf('%s | %.3f us',allNames{k},allTimes(k)*1e6), ...
        'Rotation',90,'FontSize',8,'Interpreter','none','VerticalAlignment','middle');
end
plot([frameEnd frameEnd]*1e6,[0 1.1*scale],':k');
xlim([-5 frameEnd*1e6+5]); ylim([-.05 2.6]*scale);
set(ax,'FontName','Microsoft YaHei','FontSize',10); grid on; box on;
xlabel('时间 (us)'); ylabel('归一化包络幅度');
title('Reader 1 完整PIE时序：标签为生成内容及持续时间（非接收测量）');

ax=axes('Parent',f,'Position',[.07 .14 .62 .29]);
% Data-0低脉冲位于码元末尾，右侧延伸以完整显示回升边沿。
fallAt=p.delimiter+p.Tari-p.PW;
riseAt=p.delimiter+p.Tari;
left=p.delimiter; right=riseAt+max(p.riseSpan/2,0.2*p.Tari);
tl=linspace(left,right,2001);
plot(tl*1e6,p.amplitude1*env(tl),'Color',[.20 .32 .66],'LineWidth',1.7); hold on;
A=p.amplitude1; B=A*p.low; dA=A-B;
thresholds=B+dA*[.1 .5 .9];
for k=1:3
    plot([left right]*1e6,[thresholds(k) thresholds(k)],':','Color',[.5 .5 .5]);
end
for bound=[p.delimiter riseAt]
    plot([bound bound]*1e6,[-.05 1.5]*scale,'--k');
end
dimensionLine(p.delimiter*1e6,riseAt*1e6,1.4*scale, ...
    sprintf('Tari / Data-0 = %.3f us',p.Tari*1e6),scale);
dimensionLine(fallAt*1e6,riseAt*1e6,thresholds(2), ...
    sprintf('PW = %.3f us',p.PW*1e6),scale);
if dA>0
    dimensionLine((fallAt-p.fallTime/2)*1e6,(fallAt+p.fallTime/2)*1e6,-.22*scale, ...
        sprintf('下降90%%-10%%：%.3f us',p.fallTime*1e6),scale);
    dimensionLine((riseAt-p.riseTime/2)*1e6,(riseAt+p.riseTime/2)*1e6,1.12*scale, ...
        sprintf('上升10%%-90%%：%.3f us',p.riseTime*1e6),scale);
    plot([fallAt-p.fallTime/2 fallAt+p.fallTime/2]*1e6,thresholds([3 1]),'ko','MarkerSize',5);
    plot([riseAt-p.riseTime/2 riseAt+p.riseTime/2]*1e6,thresholds([1 3]),'ko','MarkerSize',5);
end
xlim([left right]*1e6); ylim([-.4 1.65]*scale);
set(ax,'FontName','Microsoft YaHei','FontSize',10); grid on; box on;
xlabel('时间 (us)'); ylabel('归一化包络幅度'); title('Data-0低脉冲局部放大：圆点为边沿测量点');
noteBox(f,[.72 .14 .27 .3],sprintf(['Reader 1 包络参数\n高幅度 A=%.4g；低幅度 B=%.4g\n' ...
    '设定深度 (A-B)/A=%.2f%%\n10%%阈值：%.4g\n50%%阈值：%.4g（PW测量位置）\n' ...
    '90%%阈值：%.4g\n阈值按 B+(A-B) x 比例计算\n无幅度差时，边沿时间不可测'], ...
    A,B,100*p.modDepth,thresholds(1),thresholds(2),thresholds(3)),11);
noteBox(f,[.06 .015 .93 .075],sprintf(['说明：边沿采用三次平滑函数，调制深度%.1f%%及边沿时间均为仿真假设，非FM13实测。\n' ...
    '完整时序不随显示窗口截断；Tari为码元时长，PW为低脉冲宽度；本图未生成标签回复。'],100*p.modDepth),11);
end

function dimensionLine(x1,x2,y,label,scale)
% 以普通线段和端点刻度表示尺寸，兼容R2016a，随坐标轴缩放。
plot([x1 x2],[y y],'-','Color',[.65 .18 .12],'LineWidth',1);
plot([x1 x1],[y-.035*scale y+.035*scale],'-','Color',[.65 .18 .12]);
plot([x2 x2],[y-.035*scale y+.035*scale],'-','Color',[.65 .18 .12]);
text((x1+x2)/2,y+.045*scale,label,'HorizontalAlignment','center', ...
    'VerticalAlignment','bottom','FontName','Microsoft YaHei','FontSize',9,'Interpreter','none');
end

function a = gateEnvelope(t,events,levels,riseSpan,fallSpan)
% 平滑边沿以原跳变时刻为50%交点，保持PIE符号时长和PW。
a = ones(size(t));
previous = 1;
for k = 1:numel(events)
    change = levels(k)-previous;
    if change ~= 0
        if change > 0, edgeTime = riseSpan; else, edgeTime = fallSpan; end
        if edgeTime == 0
            step = double(t >= events(k));
        else
            u = min(1,max(0,(t-events(k))/edgeTime+0.5));
            step = u.^2.*(3-2*u);
        end
        a = a + change*step;
    end
    previous = levels(k);
end
end
