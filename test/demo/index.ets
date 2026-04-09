import audio from '@ohos.multimedia.audio';
import abilityAccessCtrl from '@ohos.abilityAccessCtrl';
import fs from '@ohos.file.fs';
import { BusinessError } from '@kit.BasicServicesKit';
import { common } from '@kit.AbilityKit';

interface NoiseReductionModeMenuItem {
  title: string;
  description: string;
  value: audio.NoiseReductionMode;
}

const LIVE_SOURCE: number = audio.SourceType.SOURCE_TYPE_LIVE;
const NR_MODE_FIDELITY: audio.NoiseReductionMode = 0 as audio.NoiseReductionMode;
const NR_MODE_PURE_VOCALS: audio.NoiseReductionMode = 1 as audio.NoiseReductionMode;
const LOG_TAG: string = 'zyy';

@Entry
@Component
struct SingleExpandablePanel {
  private liveStreamInfo: audio.AudioStreamInfo = {
    samplingRate: audio.AudioSamplingRate.SAMPLE_RATE_48000,
    channels: audio.AudioChannel.CHANNEL_2,
    sampleFormat: audio.AudioSampleFormat.SAMPLE_FORMAT_S16LE,
    encodingType: audio.AudioEncodingType.ENCODING_TYPE_RAW
  };
  private audioManager = audio.getAudioManager();
  private streamManager = this.audioManager.getStreamManager();
  private effectManager = this.audioManager.getEffectManager();
  private atManager = abilityAccessCtrl.createAtManager();
  private localLiveCapturer: audio.AudioCapturer | null | undefined = undefined;
  private currentLiveInfo: Readonly<audio.AudioCapturerChangeInfo> | undefined = undefined;
  private noiseReductionSettingCallback: ((action: audio.NoiseReductionConfigAction) => void) | undefined = undefined;
  private subscribedNoiseReductionDevice: audio.AudioDeviceDescriptor | undefined = undefined;
  private recordFileFd: number = -1;
  private recordFilePath: string = '';
  private recordedBytes: number = 0;
  private liveReadDataCallback: ((buffer: ArrayBuffer) => void) | undefined = undefined;
  private lastRecordStatusUpdateMs: number = 0;
  private playbackRenderer: audio.AudioRenderer | null | undefined = undefined;
  private playbackToken: number = 0;

  @State isPanelExpand: boolean = true;
  @State menuItems: NoiseReductionModeMenuItem[] = [
    { title: '原声', description: '保真模式', value: NR_MODE_FIDELITY },
    { title: '纯净人声', description: '人声增强模式', value: NR_MODE_PURE_VOCALS },
  ];
  @State modeSelectOptions: SelectOption[] = [
    { value: '原声' },
    { value: '纯净人声' },
  ];
  @State selectedMenu: number = 0;
  @State liveStatusText: string = '正在准备直播录音流...';
  @State currentModeText: string = '当前档位：未知';
  @State lastResultText: string = '等待降噪接口调用';
  @State localLiveRunning: boolean = false;
  @State isRecording: boolean = false;
  @State hasRecordedFile: boolean = false;
  @State isPlayingRecord: boolean = false;
  @State isNoiseReductionSettingSubscribed: boolean = false;
  @State recordStateText: string = '录音状态：未开始';
  @State playStateText: string = '播放状态：未播放';
  @State recordFileText: string = '录音文件：未生成';
  @State recordDataText: string = '录音数据：0 B';
  @State supportedModesResultText: string = '支持模式接口：未调用';
  @State capabilityUpdateResultText: string = '能力更新接口：未调用';
  @State settingChangeResultText: string = '设置变更回调：未订阅';

  aboutToAppear(): void {
    void this.initPage();
  }

  aboutToDisappear(): void {
    void this.releasePageResources();
  }

  private async initPage(): Promise<void> {
    const granted: boolean = await this.requestMicrophonePermission();
    if (!granted) {
      this.liveStatusText = '麦克风权限未授权';
      this.currentModeText = '当前档位：未知';
      console.info(`${LOG_TAG} requestMicrophonePermission denied`);
      return;
    }
    await this.refreshLiveInfo();
    if (!this.localLiveRunning) {
      this.recordStateText = '录音状态：待开始';
    }
  }

  private async requestMicrophonePermission(): Promise<boolean> {
    try {
      const context = getContext(this) as common.UIAbilityContext;
      const data = await this.atManager.requestPermissionsFromUser(context, ['ohos.permission.MICROPHONE']);
      console.info(`${LOG_TAG} requestMicrophonePermission result=${JSON.stringify(data)}`);
      return data.authResults.length > 0 && data.authResults[0] === 0;
    } catch (error) {
      this.handleError('requestMicrophonePermission', error);
      return false;
    }
  }

  private async releasePageResources(): Promise<void> {
    this.unsubscribeNoiseReductionSettingChange();
    await this.stopPlayback(false);
    await this.stopSelfLive();
  }

  private async ensureCurrentLiveInfo(retryCount: number = 4): Promise<boolean> {
    for (let i = 0; i < retryCount; i++) {
      await this.refreshLiveInfo();
      if (this.currentLiveInfo && this.currentLiveInfo.deviceDescriptors &&
        this.currentLiveInfo.deviceDescriptors.length > 0) {
        return true;
      }
      await this.delay(150);
    }
    return false;
  }

  private delay(ms: number): Promise<void> {
    return new Promise((resolve) => {
      setTimeout(() => resolve(), ms);
    });
  }

  private getErrorCode(error: Object): number {
    const businessError = error as BusinessError;
    return businessError?.code ?? -1;
  }

  private getModeTitle(mode: audio.NoiseReductionMode): string {
    return mode === this.menuItems[1].value ? this.menuItems[1].title : this.menuItems[0].title;
  }

  private formatModeList(modes: Array<audio.NoiseReductionMode>): string {
    if (modes.length === 0) {
      return '空';
    }
    return modes.map((mode: audio.NoiseReductionMode) => this.getModeTitle(mode)).join(' / ');
  }

  private getRecordFilePath(): string {
    const context = getContext(this) as common.Context;
    return `${context.cacheDir}/live_capture_${Date.now()}.pcm`;
  }

  private getReadableBytes(bytes: number): string {
    if (bytes < 1024) {
      return `${bytes} B`;
    }
    if (bytes < 1024 * 1024) {
      return `${(bytes / 1024).toFixed(2)} KB`;
    }
    return `${(bytes / (1024 * 1024)).toFixed(2)} MB`;
  }

  private updateRecordStatus(force: boolean = false): void {
    const now = Date.now();
    if (!force && now - this.lastRecordStatusUpdateMs < 500) {
      return;
    }
    this.lastRecordStatusUpdateMs = now;
    this.recordFileText = this.recordFilePath.length > 0 ? `录音文件：${this.recordFilePath}` : '录音文件：未生成';
    this.recordDataText = `录音数据：${this.getReadableBytes(this.recordedBytes)}`;
  }

  private prepareRecordFile(): void {
    this.closeRecordFile();
    this.recordFilePath = this.getRecordFilePath();
    const file = fs.openSync(this.recordFilePath, fs.OpenMode.CREATE | fs.OpenMode.READ_WRITE);
    this.recordFileFd = file.fd;
    this.recordedBytes = 0;
    this.lastRecordStatusUpdateMs = 0;
    this.updateRecordStatus(true);
  }

  private closeRecordFile(): void {
    if (this.recordFileFd >= 0) {
      try {
        fs.closeSync(this.recordFileFd);
      } catch (error) {
        console.error(`${LOG_TAG} closeRecordFile failed, error=${JSON.stringify(error)}`);
      }
    }
    this.recordFileFd = -1;
  }

  private registerReadDataCallback(): void {
    if (!this.localLiveCapturer || this.liveReadDataCallback) {
      return;
    }
    this.liveReadDataCallback = (buffer: ArrayBuffer): void => {
      if (!this.isRecording || this.recordFileFd < 0 || buffer.byteLength === 0) {
        return;
      }
      try {
        fs.writeSync(this.recordFileFd, buffer);
        this.recordedBytes += buffer.byteLength;
        this.updateRecordStatus();
      } catch (error) {
        this.recordDataText = '录音数据：写入失败';
        console.error(`${LOG_TAG} write live pcm failed, error=${JSON.stringify(error)}`);
      }
    };
    this.localLiveCapturer.on('readData', this.liveReadDataCallback);
  }

  private unregisterReadDataCallback(): void {
    if (!this.localLiveCapturer || !this.liveReadDataCallback) {
      this.liveReadDataCallback = undefined;
      return;
    }
    try {
      this.localLiveCapturer.off('readData', this.liveReadDataCallback);
    } catch (error) {
      console.error(`${LOG_TAG} unregister readData failed, error=${JSON.stringify(error)}`);
    }
    this.liveReadDataCallback = undefined;
  }

  private createPlaybackRendererOptions(): audio.AudioRendererOptions {
    return {
      streamInfo: this.liveStreamInfo,
      rendererInfo: {
        content: audio.ContentType.CONTENT_TYPE_MUSIC,
        usage: audio.StreamUsage.STREAM_USAGE_MUSIC,
        rendererFlags: 0
      }
    };
  }

  private readRecordedBuffer(): ArrayBuffer {
    if (this.recordFilePath.length === 0) {
      return new ArrayBuffer(0);
    }
    let fd: number = -1;
    try {
      const stats = fs.statSync(this.recordFilePath);
      if (stats.size <= 0) {
        return new ArrayBuffer(0);
      }
      const file = fs.openSync(this.recordFilePath, fs.OpenMode.READ_ONLY);
      fd = file.fd;
      const buffer = new ArrayBuffer(stats.size);
      fs.readSync(fd, buffer);
      return buffer;
    } catch (error) {
      console.error(`${LOG_TAG} readRecordedBuffer failed, error=${JSON.stringify(error)}`);
      return new ArrayBuffer(0);
    } finally {
      if (fd >= 0) {
        fs.closeSync(fd);
      }
    }
  }

  private getPlaybackChunkSize(renderer: audio.AudioRenderer): number {
    try {
      const size = Number(renderer.getBufferSizeSync());
      return size > 0 ? size : 4096;
    } catch (error) {
      console.error(`${LOG_TAG} getPlaybackChunkSize failed, error=${JSON.stringify(error)}`);
      return 4096;
    }
  }

  private async releasePlaybackRenderer(renderer: audio.AudioRenderer | null | undefined): Promise<void> {
    if (!renderer) {
      return;
    }
    try {
      await renderer.release();
    } catch (error) {
      console.error(`${LOG_TAG} releasePlaybackRenderer failed, error=${JSON.stringify(error)}`);
    }
  }

  private async stopPlayback(updateText: boolean = true): Promise<void> {
    this.playbackToken += 1;
    const renderer = this.playbackRenderer;
    this.playbackRenderer = undefined;
    if (renderer) {
      try {
        await renderer.stop();
      } catch (error) {
        console.error(`${LOG_TAG} stopPlayback.stop failed, error=${JSON.stringify(error)}`);
      }
      await this.releasePlaybackRenderer(renderer);
    }
    this.isPlayingRecord = false;
    if (updateText) {
      this.playStateText = '播放状态：已停止';
    }
  }

  private async startRecording(): Promise<void> {
    if (!this.localLiveCapturer || !this.localLiveRunning) {
      await this.startSelfLive();
      await this.ensureCurrentLiveInfo();
    }
    if (!this.localLiveCapturer) {
      return;
    }
    if (this.isRecording) {
      return;
    }
    if (this.isPlayingRecord) {
      await this.stopPlayback(false);
    }
    this.prepareRecordFile();
    this.isRecording = true;
    this.hasRecordedFile = false;
    this.recordStateText = '录音状态：录制中';
    this.playStateText = '播放状态：未播放';
  }

  private async pauseRecording(): Promise<void> {
    if (!this.isRecording) {
      return;
    }
    const hasRecordedFile = this.recordedBytes > 0 && this.recordFilePath.length > 0;
    const finalRecordFilePath = this.recordFilePath;
    this.isRecording = false;
    this.closeRecordFile();
    this.updateRecordStatus(true);
    this.hasRecordedFile = hasRecordedFile;
    await this.stopSelfLive();
    await this.refreshLiveInfo();
    if (hasRecordedFile) {
      this.recordStateText = '录音状态：已暂停，直播流已停止，可播放';
    } else {
      this.recordStateText = '录音状态：已暂停，直播流已停止，无有效数据';
    }
  }

  private async playRecording(): Promise<void> {
    if (this.isPlayingRecord) {
      await this.stopPlayback();
      return;
    }
    if (this.isRecording) {
      return;
    }
    if (!this.hasRecordedFile || this.recordFilePath.length === 0) {
      return;
    }
    const pcmBuffer = this.readRecordedBuffer();
    if (pcmBuffer.byteLength === 0) {
      return;
    }

    let renderer: audio.AudioRenderer | null | undefined = undefined;
    const playbackToken = ++this.playbackToken;
    try {
      renderer = await audio.createAudioRenderer(this.createPlaybackRendererOptions());
      if (!renderer) {
        throw new Error('createAudioRenderer returned null');
      }
      this.playbackRenderer = renderer;
      this.isPlayingRecord = true;
      this.playStateText = '播放状态：播放中';
      await renderer.start();

      const chunkSize = this.getPlaybackChunkSize(renderer);
      for (let offset = 0; offset < pcmBuffer.byteLength; offset += chunkSize) {
        if (playbackToken !== this.playbackToken) {
          return;
        }
        const chunk = pcmBuffer.slice(offset, Math.min(offset + chunkSize, pcmBuffer.byteLength));
        await renderer.write(chunk);
      }
      if (playbackToken === this.playbackToken) {
        await renderer.drain();
      }
      if (playbackToken === this.playbackToken) {
        this.playStateText = '播放状态：播放完成';
      }
    } catch (error) {
      if (playbackToken === this.playbackToken) {
        this.playStateText = '播放状态：播放失败';
        this.handleError('playRecording', error as Object);
      }
    } finally {
      const ownsRenderer = this.playbackRenderer === renderer;
      if (ownsRenderer) {
        this.playbackRenderer = undefined;
      }
      if (renderer && ownsRenderer) {
        try {
          await renderer.stop();
        } catch (_) {
        }
        await this.releasePlaybackRenderer(renderer);
      }
      if (playbackToken === this.playbackToken) {
        this.isPlayingRecord = false;
      }
    }
  }

  private async startSelfLive(): Promise<void> {
    if (this.localLiveCapturer) {
      return;
    }

    try {
      const capturerInfo: audio.AudioCapturerInfo = {
          source: audio.SourceType.SOURCE_TYPE_LIVE,
          capturerFlags: 0
      };
      const capturerOptions: audio.AudioCapturerOptions = {
        streamInfo: this.liveStreamInfo,
        capturerInfo: capturerInfo
      };

      this.localLiveCapturer = await audio.createAudioCapturer(capturerOptions);
      if (this.localLiveCapturer) {
        this.registerReadDataCallback();
        await this.localLiveCapturer.start();
      }
      this.localLiveRunning = true;
      this.updateRecordStatus(true);
      this.recordStateText = '录音状态：未开始';
      console.info(
        `${LOG_TAG} startSelfLive success, source=${audio.SourceType.SOURCE_TYPE_LIVE}, running=${this.localLiveRunning}, ` +
        `recordFile=${this.recordFilePath}`
      );
    } catch (error) {
      this.unregisterReadDataCallback();
      this.closeRecordFile();
      this.recordFilePath = '';
      this.updateRecordStatus(true);
      this.localLiveCapturer = undefined;
      this.localLiveRunning = false;
      this.isRecording = false;
      this.handleError('startSelfLive', error);
    }
  }

  private async stopSelfLive(): Promise<void> {
    if (!this.localLiveCapturer) {
      this.localLiveRunning = false;
      return;
    }

    try {
      await this.localLiveCapturer.stop();
    } catch (error) {
      this.handleError('stopSelfLive.stop', error);
    }

    const hasRecordingData = this.recordedBytes > 0 && this.recordFilePath.length > 0;
    this.isRecording = false;
    this.unregisterReadDataCallback();

    try {
      await this.localLiveCapturer.release();
    } catch (error) {
      this.handleError('stopSelfLive.release', error);
    }

    this.closeRecordFile();
    this.updateRecordStatus(true);
    this.hasRecordedFile = hasRecordingData;
    this.recordStateText = hasRecordingData ? '录音状态：直播流已停止，录音可播放' : '录音状态：直播流已停止';
    this.localLiveCapturer = undefined;
    this.localLiveRunning = false;
  }

  private async refreshLiveInfo(): Promise<void> {
    try {
      await this.delay(200);
      const infos: audio.AudioCapturerChangeInfoArray = await this.streamManager.getCurrentAudioCapturerInfoArray();
      const liveInfo: Readonly<audio.AudioCapturerChangeInfo> | undefined =
        infos.find((item: Readonly<audio.AudioCapturerChangeInfo>) => item.capturerInfo.source === LIVE_SOURCE);
      if (!liveInfo || !liveInfo.deviceDescriptors || liveInfo.deviceDescriptors.length === 0) {
        this.currentLiveInfo = undefined;
        this.liveStatusText = '未发现直播录音流';
        this.currentModeText = '当前档位：未知';
        return;
      }

      this.currentLiveInfo = liveInfo;
      const device = liveInfo.deviceDescriptors[0];
      this.liveStatusText =
        `已发现直播录音流，uid=${liveInfo.clientUid}，streamId=${liveInfo.streamId}，` +
        `设备=${device.displayName ?? device.name ?? '未知设备'}`;
      console.info(
        `${LOG_TAG} refreshLiveInfo success, uid=${liveInfo.clientUid}, streamId=${liveInfo.streamId}, ` +
        `device=${device.displayName ?? device.name ?? '未知设备'}`
      );
      this.loadCurrentMode();
    } catch (error) {
      this.handleError('refreshLiveInfo', error);
    }
  }

  private loadCurrentMode(): void {
    if (!this.currentLiveInfo) {
      return;
    }

    try {
      const mode: audio.NoiseReductionMode = this.effectManager.getNoiseReductionMode(
        this.currentLiveInfo.clientUid,
        this.currentLiveInfo.deviceDescriptors[0]
      );
      console.info(`zyy getNoiseReductionMode success, uid=${this.currentLiveInfo.clientUid}, mode=${mode}`);
      this.selectedMenu = mode === this.menuItems[1].value ? 1 : 0;
      this.currentModeText = `当前档位：${this.menuItems[this.selectedMenu].title}`;
      this.lastResultText = '查询降噪档位成功';
      console.info(
        `${LOG_TAG} getNoiseReductionMode success, uid=${this.currentLiveInfo.clientUid}, ` +
        `mode=${mode}, title=${this.menuItems[this.selectedMenu].title}`
      );
    } catch (error) {
      this.handleError('getNoiseReductionMode', error);
    }
  }

  private async applyMode(index: number): Promise<void> {
    const item = this.menuItems[index];
    if (!this.currentLiveInfo) {
      const ready = await this.ensureCurrentLiveInfo(3);
      if (!ready) {
        this.lastResultText = '设置降噪模式失败，未发现直播录音流';
        return;
      }
    }
    if (!this.currentLiveInfo) {
      this.lastResultText = '设置降噪模式失败，未发现直播录音流';
      return;
    }

    try {
      this.effectManager.setNoiseReductionMode(
        this.currentLiveInfo.clientUid,
        this.currentLiveInfo.deviceDescriptors[0],
        item.value
      );
      this.selectedMenu = index;
      this.currentModeText = `当前档位：${item.title}`;
      this.lastResultText = `设置${item.title}成功`;
      console.info(
        `${LOG_TAG} setNoiseReductionMode success, uid=${this.currentLiveInfo.clientUid}, ` +
        `mode=${item.value}, title=${item.title}`
      );
    } catch (error) {
      this.handleError('setNoiseReductionMode', error);
    }
  }

  private async querySupportedNoiseReductionModes(): Promise<void> {
    if (!this.currentLiveInfo) {
      const ready = await this.ensureCurrentLiveInfo(3);
      if (!ready || !this.currentLiveInfo) {
        this.supportedModesResultText = '支持模式接口：失败，未发现直播录音流';
        return;
      }
    }

    try {
      const modes = this.effectManager.getSupportedNoiseReductionModes(this.currentLiveInfo.deviceDescriptors[0]);
      this.supportedModesResultText = `支持模式接口：成功，${this.formatModeList(modes)}`;
      console.info(`${LOG_TAG} getSupportedNoiseReductionModes success, modes=${JSON.stringify(modes)}`);
    } catch (error) {
      this.supportedModesResultText = `支持模式接口：失败，错误码=${this.getErrorCode(error)}`;
      console.error(`${LOG_TAG} getSupportedNoiseReductionModes failed, error=${JSON.stringify(error)}`);
    }
  }

  private async updateNoiseReductionCapability(): Promise<void> {
    if (!this.currentLiveInfo) {
      const ready = await this.ensureCurrentLiveInfo(3);
      if (!ready || !this.currentLiveInfo) {
        this.capabilityUpdateResultText = '能力更新接口：失败，未发现直播录音流';
        return;
      }
    }

    try {
      const capability: audio.NoiseReductionCapability = {
        device: this.currentLiveInfo.deviceDescriptors[0],
        supportedModes: [NR_MODE_FIDELITY, NR_MODE_PURE_VOCALS]
      };
      this.effectManager.updateDeviceNoiseReductionCapability(capability);
      this.capabilityUpdateResultText = '能力更新接口：成功，已上报原声/纯净人声';
      console.info(`${LOG_TAG} updateDeviceNoiseReductionCapability success`);
    } catch (error) {
      this.capabilityUpdateResultText = `能力更新接口：失败，错误码=${this.getErrorCode(error)}`;
      console.error(`${LOG_TAG} updateDeviceNoiseReductionCapability failed, error=${JSON.stringify(error)}`);
    }
  }

  private subscribeNoiseReductionSettingChange(device: audio.AudioDeviceDescriptor): void {
    if (this.noiseReductionSettingCallback) {
      return;
    }
    this.noiseReductionSettingCallback = (action: audio.NoiseReductionConfigAction): void => {
      const deviceName = action.device.displayName ?? action.device.name ?? '未知设备';
      this.settingChangeResultText =
        `设置变更回调：成功，设备=${deviceName}，档位=${this.getModeTitle(action.noiseReductionMode)}`;
      console.info(`${LOG_TAG} onNoiseReductionSettingChange callback, mode=${action.noiseReductionMode}, app=${action.appName}`);
    };
    this.effectManager.onNoiseReductionSettingChange(device, this.noiseReductionSettingCallback);
    this.subscribedNoiseReductionDevice = device;
    this.isNoiseReductionSettingSubscribed = true;
    this.settingChangeResultText = '设置变更回调：订阅成功，请切换降噪档位验证';
  }

  private unsubscribeNoiseReductionSettingChange(): void {
    if (!this.noiseReductionSettingCallback || !this.subscribedNoiseReductionDevice) {
      this.noiseReductionSettingCallback = undefined;
      this.subscribedNoiseReductionDevice = undefined;
      this.isNoiseReductionSettingSubscribed = false;
      return;
    }
    try {
      this.effectManager.offNoiseReductionSettingChange(
        this.subscribedNoiseReductionDevice,
        this.noiseReductionSettingCallback
      );
      this.settingChangeResultText = '设置变更回调：已取消订阅';
    } catch (error) {
      this.settingChangeResultText = `设置变更回调：取消订阅失败，错误码=${this.getErrorCode(error)}`;
      console.error(`${LOG_TAG} offNoiseReductionSettingChange failed, error=${JSON.stringify(error)}`);
    }
    this.noiseReductionSettingCallback = undefined;
    this.subscribedNoiseReductionDevice = undefined;
    this.isNoiseReductionSettingSubscribed = false;
  }

  private async toggleNoiseReductionSettingChange(): Promise<void> {
    if (this.isNoiseReductionSettingSubscribed) {
      this.unsubscribeNoiseReductionSettingChange();
      return;
    }
    if (!this.currentLiveInfo) {
      const ready = await this.ensureCurrentLiveInfo(3);
      if (!ready || !this.currentLiveInfo) {
        this.settingChangeResultText = '设置变更回调：订阅失败，未发现直播录音流';
        return;
      }
    }
    try {
      this.subscribeNoiseReductionSettingChange(this.currentLiveInfo.deviceDescriptors[0]);
    } catch (error) {
      this.settingChangeResultText = `设置变更回调：订阅失败，错误码=${this.getErrorCode(error)}`;
      console.error(`${LOG_TAG} onNoiseReductionSettingChange failed, error=${JSON.stringify(error)}`);
    }
  }

  private handleError(scene: string, error: Object): void {
    const businessError = error as BusinessError;
    const code = businessError?.code ?? -1;
    const message = businessError?.message ?? '未知错误';
    if (scene === 'getNoiseReductionMode') {
      this.lastResultText = `getNoiseReductionMode失败，错误码=${code}`;
    } else if (scene === 'setNoiseReductionMode') {
      this.lastResultText = `setNoiseReductionMode失败，错误码=${code}`;
    }
    console.error(`SingleExpandablePanel ${scene} failed, code=${code}, message=${message}`);
  }

  private getLiveBadgeText(): string {
    return this.localLiveRunning ? 'LIVE 运行中' : 'LIVE 待启动';
  }

  private getLiveBadgeBgColor(): string {
    return this.localLiveRunning ? '#DDEFE3' : '#E7ECE9';
  }

  private getLiveBadgeFontColor(): string {
    return this.localLiveRunning ? '#1C5B37' : '#4B5563';
  }

  private getRecordBadgeText(): string {
    if (this.isRecording) {
      return '录制中';
    }
    if (this.hasRecordedFile) {
      return '录音就绪';
    }
    return '未录制';
  }

  private getRecordBadgeBgColor(): string {
    if (this.isRecording) {
      return '#FFE7CF';
    }
    if (this.hasRecordedFile) {
      return '#F7EAC4';
    }
    return '#ECEFF1';
  }

  private getRecordBadgeFontColor(): string {
    if (this.isRecording) {
      return '#A14B10';
    }
    if (this.hasRecordedFile) {
      return '#8A5A00';
    }
    return '#4B5563';
  }

  private getPlayBadgeText(): string {
    if (this.isPlayingRecord) {
      return '播放中';
    }
    if (this.hasRecordedFile) {
      return '可回放';
    }
    return '未播放';
  }

  private getPlayBadgeBgColor(): string {
    if (this.isPlayingRecord) {
      return '#E2EAFF';
    }
    if (this.hasRecordedFile) {
      return '#E8E8F8';
    }
    return '#ECEFF1';
  }

  private getPlayBadgeFontColor(): string {
    if (this.isPlayingRecord) {
      return '#224A98';
    }
    if (this.hasRecordedFile) {
      return '#4D3E91';
    }
    return '#4B5563';
  }

  private getModeAccentColor(): string {
    return this.selectedMenu === 0 ? '#204D3F' : '#A85722';
  }

  private getSelectedModeDescription(): string {
    return this.menuItems[this.selectedMenu].description;
  }

  @Builder
  private buildStatusBadge(text: string, bgColor: string, fontColor: string) {
    Text(text)
      .fontSize(12)
      .fontWeight(FontWeight.Medium)
      .fontColor(fontColor)
      .padding({ left: 12, right: 12, top: 6, bottom: 6 })
      .backgroundColor(bgColor)
      .borderRadius(999)
  }

  @Builder
  private buildMetricCard(title: string, value: string, bgColor: string, valueColor: string) {
    Column({ space: 8 }) {
      Text(title)
        .fontSize(12)
        .fontColor('#5B665E')
        .width('100%')

      Text(value)
        .fontSize(18)
        .fontWeight(FontWeight.Bold)
        .fontColor(valueColor)
        .width('100%')
        .maxLines(2)
        .textOverflow({ overflow: TextOverflow.Ellipsis })
    }
    .width('48%')
    .padding(14)
    .backgroundColor(bgColor)
    .borderRadius(20)
  }

  @Builder
  private buildDetailBlock(title: string, value: string, surfaceColor: string) {
    Column({ space: 8 }) {
      Text(title)
        .fontSize(12)
        .fontColor('#667065')
        .width('100%')

      Text(value)
        .fontSize(14)
        .fontColor('#18231E')
        .width('100%')
        .maxLines(3)
        .textOverflow({ overflow: TextOverflow.Ellipsis })
    }
    .width('100%')
    .padding(14)
    .backgroundColor(surfaceColor)
    .borderRadius(18)
  }

  @Builder
  private buildHeader() {
    Column({ space: 18 }) {
      Row({ space: 12 }) {
        Column({ space: 8 }) {
          Text('LIVE NOISE REDUCTION LAB')
            .fontSize(11)
            .fontColor('#C9D9CF')

          Text('直播降噪验证台')
            .fontSize(28)
            .fontWeight(FontWeight.Bold)
            .fontColor('#F8FBF7')

          Text('围绕直播流生命周期、录音回放和降噪档位切换，验证面板行为是否符合预期。')
            .fontSize(13)
            .fontColor('#D7E2DB')
            .maxLines(2)
            .textOverflow({ overflow: TextOverflow.Ellipsis })
        }
        .layoutWeight(1)
        .alignItems(HorizontalAlign.Start)

        Button(this.isPanelExpand ? '收起档位' : '展开档位')
          .height(38)
          .fontSize(13)
          .fontColor('#173228')
          .backgroundColor('#F2E9D1')
          .borderRadius(20)
          .padding({ left: 16, right: 16 })
          .onClick(() => {
            this.isPanelExpand = !this.isPanelExpand;
          })
      }
      .width('100%')

      Row({ space: 8 }) {
        this.buildStatusBadge(this.getLiveBadgeText(), this.getLiveBadgeBgColor(), this.getLiveBadgeFontColor())
        this.buildStatusBadge(this.getRecordBadgeText(), this.getRecordBadgeBgColor(), this.getRecordBadgeFontColor())
        this.buildStatusBadge(this.getPlayBadgeText(), this.getPlayBadgeBgColor(), this.getPlayBadgeFontColor())
      }
      .width('100%')
    }
    .width('100%')
    .padding(20)
    .backgroundColor('#18392F')
    .borderRadius(28)
    .shadow({ radius: 28, offsetX: 0, offsetY: 12, color: '#2618392F' })
  }

  @Builder
  private buildStatusArea() {
    Column({ space: 16 }) {
      Column({ space: 12 }) {
        Text('操作区')
          .fontSize(18)
          .fontWeight(FontWeight.Bold)
          .fontColor('#18231E')
          .width('100%')

        Text(this.lastResultText)
          .fontSize(13)
          .fontColor('#627064')
          .width('100%')
          .maxLines(2)
          .textOverflow({ overflow: TextOverflow.Ellipsis })
          .padding({ left: 4, right: 4, top: 2, bottom: 6 })

        Row({ space: 10 }) {
          Button('刷新直播流信息')
            .layoutWeight(1)
            .height(46)
            .fontSize(14)
            .fontColor('#173228')
            .backgroundColor('#E7F1EA')
            .borderRadius(18)
            .onClick(async () => {
              await this.refreshLiveInfo();
            })

          Button(this.localLiveRunning ? '重启直播流' : '辅助起直播流')
            .layoutWeight(1)
            .height(46)
            .fontSize(14)
            .fontColor('#F7FBF9')
            .backgroundColor('#214538')
            .borderRadius(18)
            .onClick(async () => {
              await this.stopSelfLive();
              await this.startSelfLive();
              await this.refreshLiveInfo();
            })
        }
        .width('100%')

        Row({ space: 10 }) {
          Button(this.isRecording ? '录制中' : '开始录制')
            .layoutWeight(1)
            .height(50)
            .fontSize(15)
            .fontColor('#FFF8F1')
            .backgroundColor(this.isRecording ? '#B85A19' : '#D4732E')
            .borderRadius(18)
            .onClick(async () => {
              await this.startRecording();
            })

          Button('暂停录制')
            .layoutWeight(1)
            .height(50)
            .fontSize(15)
            .fontColor('#5B3B00')
            .backgroundColor('#F4E3B9')
            .borderRadius(18)
            .onClick(async () => {
              await this.pauseRecording();
            })

          Button(this.isPlayingRecord ? '停止播放' : '播放录音')
            .layoutWeight(1)
            .height(50)
            .fontSize(15)
            .fontColor('#F7F9FF')
            .backgroundColor(this.isPlayingRecord ? '#8E3B41' : '#30579B')
            .borderRadius(18)
            .onClick(async () => {
              await this.playRecording();
            })
        }
        .width('100%')

        Column({ space: 10 }) {
          Text('验收接口')
            .fontSize(18)
            .fontWeight(FontWeight.Bold)
            .fontColor('#18231E')
            .width('100%')

          Text('用于验收 getSupportedNoiseReductionModes、updateDeviceNoiseReductionCapability 和设置变更回调。')
            .fontSize(13)
            .fontColor('#627064')
            .width('100%')

          Row({ space: 10 }) {
            Button('查支持模式')
              .layoutWeight(1)
              .height(46)
              .fontSize(14)
              .fontColor('#173228')
              .backgroundColor('#E7F1EA')
              .borderRadius(18)
              .onClick(async () => {
                await this.querySupportedNoiseReductionModes();
              })

            Button('更新能力')
              .layoutWeight(1)
              .height(46)
              .fontSize(14)
              .fontColor('#5A3900')
              .backgroundColor('#F4E3B9')
              .borderRadius(18)
              .onClick(async () => {
                await this.updateNoiseReductionCapability();
              })

            Button(this.isNoiseReductionSettingSubscribed ? '取消订阅回调' : '订阅设置回调')
              .layoutWeight(1)
              .height(46)
              .fontSize(14)
              .fontColor('#F7F9FF')
              .backgroundColor(this.isNoiseReductionSettingSubscribed ? '#8E3B41' : '#30579B')
              .borderRadius(18)
              .onClick(async () => {
                await this.toggleNoiseReductionSettingChange();
              })
          }
          .width('100%')

          this.buildDetailBlock('支持模式结果', this.supportedModesResultText, '#F7FAF8')
          this.buildDetailBlock('能力更新结果', this.capabilityUpdateResultText, '#F7FAF8')
          this.buildDetailBlock('设置变更回调', this.settingChangeResultText, '#F7FAF8')
        }
        .width('100%')
      }
      .width('100%')
      .padding(18)
      .backgroundColor('#FFFFFF')
      .borderRadius(24)
      .borderWidth(1)
      .borderColor('#DAE5DB')
    }
    .width('100%')
  }

  @Builder
  private buildModeMenu() {
    Column({ space: 14 }) {
      Row() {
        Column({ space: 6 }) {
          Text('降噪档位')
            .fontSize(18)
            .fontWeight(FontWeight.Bold)
            .fontColor('#18231E')
            .width('100%')

        Text(`当前模式：${this.menuItems[this.selectedMenu].title}`)
            .fontSize(13)
            .fontColor('#627064')
            .width('100%')
        }
        .layoutWeight(1)
        .alignItems(HorizontalAlign.Start)

        Text('下拉切换')
          .fontSize(12)
          .fontColor('#5D6A62')
          .padding({ left: 12, right: 12, top: 6, bottom: 6 })
          .backgroundColor('#EEF3ED')
          .borderRadius(999)
      }
      .width('100%')

      Column({ space: 12 }) {
        Select(this.modeSelectOptions)
          .width('100%')
          .selected(this.selectedMenu)
          .value(this.menuItems[this.selectedMenu].title)
          .font({ size: 16, weight: 700 })
          .fontColor('#18231E')
          .selectedOptionFont({ size: 16, weight: 700 })
          .optionFont({ size: 15, weight: 500 })
          .menuAlign(MenuAlignType.START, { dx: 0, dy: 0 })
          .onSelect((index: number, _text: string) => {
            void this.applyMode(index);
          })

        this.buildDetailBlock('模式说明', this.getSelectedModeDescription(), '#F7FAF8')

        Row({ space: 10 }) {
          this.buildMetricCard('当前选择', this.menuItems[this.selectedMenu].title, '#EEF2F7', this.getModeAccentColor())
          this.buildMetricCard('档位值', `${this.menuItems[this.selectedMenu].value}`, '#F9F2E8', '#8F4C1A')
        }
        .width('100%')
      }
      .width('100%')
    }
    .width('100%')
    .padding(18)
    .backgroundColor('#FFFFFF')
    .borderRadius(24)
    .borderWidth(1)
    .borderColor('#DAE5DB')
    .shadow({ radius: 18, offsetX: 0, offsetY: 8, color: '#1218392F' })
  }

  build() {
    Scroll() {
      Column({ space: 18 }) {
        this.buildHeader()
        this.buildStatusArea()
        if (this.isPanelExpand) {
          this.buildModeMenu()
        }
      }
      .width('100%')
      .padding({ left: 16, right: 16, top: 20, bottom: 28 })
    }
    .scrollBar(BarState.Off)
    .width('100%')
    .height('100%')
    .backgroundColor('#EEF2EB')
  }
}
