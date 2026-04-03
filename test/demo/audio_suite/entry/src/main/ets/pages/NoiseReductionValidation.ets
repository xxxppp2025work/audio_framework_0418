/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. All rights reserved.
 */

import audio from '@ohos.multimedia.audio';
import { BusinessError } from '@kit.BasicServicesKit';
import { Logger } from '../utils/Logger';

const TAG: string = 'AudioEditTestApp_NoiseReductionValidation';
const LOCAL_NETWORK_ID: string = 'LocalDevice';
const INPUT_DEVICE_ROLE: number = 1;
const LIVE_SOURCE: number = audio.SourceType.SOURCE_TYPE_LIVE;

interface DemoDeviceDescriptor {
  id?: number;
  deviceRole?: number;
  deviceType?: number;
  displayName?: string;
  name?: string;
  address?: string;
  networkId?: string;
}

interface DemoCapturerInfo {
  streamId: number;
  clientUid: number;
  capturerState: number;
  muted?: boolean;
  capturerInfo: {
    source: number;
    capturerFlags?: number;
  };
  deviceDescriptors: DemoDeviceDescriptor[];
}

interface DemoNoiseReductionCapability {
  device: DemoDeviceDescriptor;
  supportedModes: number[];
}

interface DemoNoiseReductionConfigAction {
  device?: DemoDeviceDescriptor;
  noiseReductionMode: number;
  appName?: string;
}

interface ModeOption {
  value: number;
  label: string;
}

const MODE_OPTIONS: ModeOption[] = [
  { value: 0, label: 'Fidelity' },
  { value: 1, label: 'Wind Noise Cancel' },
  { value: 2, label: 'Balanced' },
  { value: 3, label: 'Pure Vocals' },
];

@Builder
export function NoiseReductionValidationBuilder() {
  NoiseReductionValidation();
}

@Component
export struct NoiseReductionValidation {
  pageInfos: NavPathStack = new NavPathStack();

  private audioManager = audio.getAudioManager();
  private streamManager = this.audioManager.getStreamManager();
  private effectManager = this.audioManager.getEffectManager();

  private localLiveCapturer: any = undefined;
  private currentNrCallbackDevice: DemoDeviceDescriptor | undefined = undefined;

  private capturerChangeCallback = (infos: DemoCapturerInfo[]) => {
    this.handleCapturerSnapshot(infos ?? []);
  };

  private noiseReductionSettingCallback = (action: DemoNoiseReductionConfigAction) => {
    this.appendLog(`noiseReduction callback mode=${this.formatMode(action.noiseReductionMode)}`);
    this.queryCurrentMode();
  };

  @State liveCapturers: DemoCapturerInfo[] = [];
  @State selectedStreamId: number = -1;
  @State supportedModes: number[] = [];
  @State currentMode: number = -1;
  @State supportFlag: boolean = false;
  @State monitorEnabled: boolean = false;
  @State localLiveRunning: boolean = false;
  @State logs: string[] = [];
  @State lastResult: string = 'No action yet';

  aboutToAppear(): void {
    this.refreshSupportFlag();
    this.refreshLiveCapturers();
  }

  aboutToDisappear(): void {
    this.unsubscribeNoiseReductionSetting();
    this.stopCapturerMonitor();
    this.stopLocalLiveCapturer();
  }

  build() {
    NavDestination() {
      Scroll() {
        Column({ space: 12 }) {
          Text('Noise Reduction Validation')
            .fontSize(24)
            .fontWeight(FontWeight.Bold)
            .fontColor(Color.White)
            .width('100%')
            .textAlign(TextAlign.Center)

          Text('This page validates SOURCE_TYPE_LIVE detection, local MIC capability, mode query/set, and LIVE callback behavior. EffectManager operations require system permission.')
            .fontSize(14)
            .fontColor('#D9D9D9')
            .width('100%')

          this.buildSummaryCard()
          this.buildActionCard()
          this.buildLiveListCard()
          this.buildModeCard()
          this.buildLogCard()
        }
        .padding(16)
        .width('100%')
        .backgroundColor('#16181C')
      }
    }
    .onReady((context: NavDestinationContext) => {
      this.pageInfos = context.pathStack;
    })
    .title('NR Validation')
  }

  @Builder
  private buildSummaryCard() {
    Column({ space: 8 }) {
      Text('Status')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')
      Text(`LIVE intelligent NR supported: ${this.supportFlag}`)
        .fontColor('#EDEDED')
        .width('100%')
      Text(`Capturer monitor: ${this.monitorEnabled}`)
        .fontColor('#EDEDED')
        .width('100%')
      Text(`Local LIVE capturer: ${this.localLiveRunning}`)
        .fontColor('#EDEDED')
        .width('100%')
      Text(`Selected streamId: ${this.selectedStreamId}`)
        .fontColor('#EDEDED')
        .width('100%')
      Text(`Current mode: ${this.currentMode >= 0 ? this.formatMode(this.currentMode) : 'N/A'}`)
        .fontColor('#EDEDED')
        .width('100%')
      Text(`Last result: ${this.lastResult}`)
        .fontColor('#9FD4FF')
        .width('100%')
    }
    .padding(16)
    .backgroundColor('#262A31')
    .borderRadius(16)
    .width('100%')
  }

  @Builder
  private buildActionCard() {
    Column({ space: 8 }) {
      Text('Actions')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')

      this.buildButtonRow('Refresh support flag', async () => {
        this.refreshSupportFlag();
      }, 'Refresh LIVE snapshot', async () => {
        await this.refreshLiveCapturers();
      })

      this.buildButtonRow(this.monitorEnabled ? 'Stop monitor' : 'Start monitor', async () => {
        if (this.monitorEnabled) {
          this.stopCapturerMonitor();
        } else {
          this.startCapturerMonitor();
        }
      }, this.localLiveRunning ? 'Stop self LIVE' : 'Start self LIVE', async () => {
        if (this.localLiveRunning) {
          await this.stopLocalLiveCapturer();
        } else {
          await this.startLocalLiveCapturer();
        }
      })

      this.buildButtonRow('Sync capability', async () => {
        this.updateCurrentDeviceCapability();
      }, 'Query supported modes', async () => {
        this.querySupportedModes();
      })

      this.buildButtonRow('Query current mode', async () => {
        this.queryCurrentMode();
      }, this.currentNrCallbackDevice ? 'Unsubscribe callback' : 'Subscribe callback', async () => {
        if (this.currentNrCallbackDevice) {
          this.unsubscribeNoiseReductionSetting();
        } else {
          this.subscribeNoiseReductionSetting();
        }
      })
    }
    .padding(16)
    .backgroundColor('#262A31')
    .borderRadius(16)
    .width('100%')
  }

  @Builder
  private buildButtonRow(leftLabel: string, leftAction: () => Promise<void>,
    rightLabel: string, rightAction: () => Promise<void>) {
    Row({ space: 8 }) {
      Button(leftLabel)
        .width('48%')
        .onClick(async () => {
          await leftAction();
        })
      Button(rightLabel)
        .width('48%')
        .onClick(async () => {
          await rightAction();
        })
    }
    .width('100%')
  }

  @Builder
  private buildLiveListCard() {
    Column({ space: 8 }) {
      Text('Detected LIVE Capturers')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')

      if (this.liveCapturers.length === 0) {
        Text('No SOURCE_TYPE_LIVE capturer detected. You can start the self LIVE capturer or use an external LIVE app.')
          .fontColor('#EDEDED')
          .width('100%')
      } else {
        ForEach(this.liveCapturers, (item: DemoCapturerInfo) => {
          Column({ space: 4 }) {
            Text(`streamId=${item.streamId} uid=${item.clientUid} state=${item.capturerState}`)
              .fontColor(Color.White)
              .width('100%')
            Text(this.formatDevice(item.deviceDescriptors?.[0]))
              .fontColor('#CFCFCF')
              .width('100%')
            Button(this.selectedStreamId === item.streamId ? 'Selected' : 'Select')
              .width(120)
              .onClick(() => {
                this.selectedStreamId = item.streamId;
                this.currentMode = -1;
                this.supportedModes = [];
                this.appendLog(`Selected LIVE stream ${item.streamId}`);
              })
          }
          .padding(12)
          .backgroundColor(this.selectedStreamId === item.streamId ? '#38547A' : '#30353D')
          .borderRadius(12)
          .width('100%')
        }, (item: DemoCapturerInfo) => `${item.streamId}_${item.clientUid}`)
      }
    }
    .padding(16)
    .backgroundColor('#262A31')
    .borderRadius(16)
    .width('100%')
  }

  @Builder
  private buildModeCard() {
    Column({ space: 8 }) {
      Text('Mode Validation')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')

      Text(`Supported modes: ${this.supportedModes.length > 0 ? this.supportedModes.map((item: number) =>
        this.formatMode(item)).join(', ') : 'N/A'}`)
        .fontColor('#EDEDED')
        .width('100%')

      ForEach(MODE_OPTIONS, (option: ModeOption) => {
        Button(`Set ${option.label}`)
          .width('100%')
          .onClick(() => {
            this.applyMode(option.value);
          })
      }, (option: ModeOption) => `${option.value}`)
    }
    .padding(16)
    .backgroundColor('#262A31')
    .borderRadius(16)
    .width('100%')
  }

  @Builder
  private buildLogCard() {
    Column({ space: 8 }) {
      Text('Logs')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')
      ForEach(this.logs, (item: string, index: number) => {
        Text(item)
          .fontSize(12)
          .fontColor('#D9D9D9')
          .width('100%')
      }, (item: string, index: number) => `${index}_${item}`)
    }
    .padding(16)
    .backgroundColor('#262A31')
    .borderRadius(16)
    .width('100%')
  }

  private async refreshLiveCapturers(): Promise<void> {
    try {
      const infos = await this.streamManager.getCurrentAudioCapturerInfoArray() as DemoCapturerInfo[];
      this.handleCapturerSnapshot(infos ?? []);
      this.lastResult = `Refreshed ${this.liveCapturers.length} LIVE capturer(s)`;
    } catch (error) {
      this.handleError('refreshLiveCapturers', error);
    }
  }

  private refreshSupportFlag(): void {
    try {
      this.supportFlag = this.streamManager.isIntelligentNoiseReductionEnabledForCurrentDevice(LIVE_SOURCE) as boolean;
      this.appendLog(`LIVE support flag=${this.supportFlag}`);
      this.lastResult = `LIVE support flag=${this.supportFlag}`;
    } catch (error) {
      this.handleError('refreshSupportFlag', error);
    }
  }

  private handleCapturerSnapshot(infos: DemoCapturerInfo[]): void {
    const liveInfos = infos.filter((item: DemoCapturerInfo) => item?.capturerInfo?.source === LIVE_SOURCE);
    this.liveCapturers = liveInfos;
    if (liveInfos.length === 0) {
      this.selectedStreamId = -1;
    } else if (!liveInfos.some((item: DemoCapturerInfo) => item.streamId === this.selectedStreamId)) {
      this.selectedStreamId = liveInfos[0].streamId;
    }
    this.appendLog(`LIVE snapshot updated, count=${liveInfos.length}`);
  }

  private startCapturerMonitor(): void {
    try {
      this.streamManager.on('audioCapturerChange', this.capturerChangeCallback);
      this.monitorEnabled = true;
      this.appendLog('Started audioCapturerChange monitor');
      this.lastResult = 'Started capturer monitor';
    } catch (error) {
      this.handleError('startCapturerMonitor', error);
    }
  }

  private stopCapturerMonitor(): void {
    if (!this.monitorEnabled) {
      return;
    }
    try {
      this.streamManager.off('audioCapturerChange', this.capturerChangeCallback);
    } catch (error) {
      this.handleError('stopCapturerMonitor', error);
      return;
    }
    this.monitorEnabled = false;
    this.appendLog('Stopped audioCapturerChange monitor');
    this.lastResult = 'Stopped capturer monitor';
  }

  private async startLocalLiveCapturer(): Promise<void> {
    if (this.localLiveCapturer) {
      return;
    }
    try {
      const liveCapturerOptions = {
        streamInfo: {
          samplingRate: audio.AudioSamplingRate.SAMPLE_RATE_48000,
          channels: audio.AudioChannel.CHANNEL_2,
          sampleFormat: audio.AudioSampleFormat.SAMPLE_FORMAT_S16LE,
          encodingType: audio.AudioEncodingType.ENCODING_TYPE_RAW
        },
        capturerInfo: {
          source: audio.SourceType.SOURCE_TYPE_LIVE,
          capturerFlags: 0
        },
        preferredInputDevice: {
          deviceRole: INPUT_DEVICE_ROLE,
          networkId: LOCAL_NETWORK_ID
        }
      };

      this.localLiveCapturer = await audio.createAudioCapturer(liveCapturerOptions);
      if (typeof this.localLiveCapturer.start === 'function') {
        await this.localLiveCapturer.start();
      }
      this.localLiveRunning = true;
      this.appendLog('Started self SOURCE_TYPE_LIVE capturer');
      this.lastResult = 'Started self LIVE capturer';
      await this.refreshLiveCapturers();
    } catch (error) {
      this.localLiveRunning = false;
      this.localLiveCapturer = undefined;
      this.handleError('startLocalLiveCapturer', error);
    }
  }

  private async stopLocalLiveCapturer(): Promise<void> {
    if (!this.localLiveCapturer) {
      this.localLiveRunning = false;
      return;
    }
    try {
      if (typeof this.localLiveCapturer.stop === 'function') {
        await this.localLiveCapturer.stop();
      }
    } catch (error) {
      this.handleError('stopLocalLiveCapturer.stop', error);
    }

    try {
      if (typeof this.localLiveCapturer.release === 'function') {
        await this.localLiveCapturer.release();
      }
    } catch (error) {
      this.handleError('stopLocalLiveCapturer.release', error);
    }

    this.localLiveCapturer = undefined;
    this.localLiveRunning = false;
    this.appendLog('Stopped self SOURCE_TYPE_LIVE capturer');
    this.lastResult = 'Stopped self LIVE capturer';
    await this.refreshLiveCapturers();
  }

  private updateCurrentDeviceCapability(): void {
    const device = this.getSelectedDevice();
    if (!device) {
      this.lastResult = 'No LIVE device selected';
      return;
    }
    try {
      const capability: DemoNoiseReductionCapability = {
        device: device,
        supportedModes: MODE_OPTIONS.map((item: ModeOption) => item.value),
      };
      this.effectManager.updateDeviceNoiseReductionCapability(capability);
      this.appendLog('Updated selected device capability');
      this.lastResult = 'Updated device capability';
    } catch (error) {
      this.handleError('updateCurrentDeviceCapability', error);
    }
  }

  private querySupportedModes(): void {
    const device = this.getSelectedDevice();
    if (!device) {
      this.lastResult = 'No LIVE device selected';
      return;
    }
    try {
      this.supportedModes = this.effectManager.getSupportedNoiseReductionModes(device) as number[];
      this.appendLog(`Supported modes=${this.supportedModes.join('/')}`);
      this.lastResult = 'Queried supported modes';
    } catch (error) {
      this.handleError('querySupportedModes', error);
    }
  }

  private queryCurrentMode(): void {
    const capturer = this.getSelectedCapturer();
    const device = this.getSelectedDevice();
    if (!capturer || !device) {
      this.lastResult = 'No LIVE capturer selected';
      return;
    }
    try {
      this.currentMode = this.effectManager.getNoiseReductionMode(capturer.clientUid, device) as number;
      this.appendLog(`Current mode=${this.formatMode(this.currentMode)}`);
      this.lastResult = `Current mode=${this.formatMode(this.currentMode)}`;
    } catch (error) {
      this.handleError('queryCurrentMode', error);
    }
  }

  private applyMode(mode: number): void {
    const capturer = this.getSelectedCapturer();
    const device = this.getSelectedDevice();
    if (!capturer || !device) {
      this.lastResult = 'No LIVE capturer selected';
      return;
    }
    try {
      this.effectManager.setNoiseReductionMode(capturer.clientUid, device, mode);
      this.currentMode = mode;
      this.appendLog(`Set mode=${this.formatMode(mode)} for uid=${capturer.clientUid}`);
      this.lastResult = `Set mode=${this.formatMode(mode)}`;
    } catch (error) {
      this.handleError(`applyMode.${mode}`, error);
    }
  }

  private subscribeNoiseReductionSetting(): void {
    const device = this.getSelectedDevice();
    if (!device) {
      this.lastResult = 'No LIVE device selected';
      return;
    }
    try {
      this.unsubscribeNoiseReductionSetting();
      this.effectManager.onNoiseReductionSettingChange(device, this.noiseReductionSettingCallback);
      this.currentNrCallbackDevice = device;
      this.appendLog('Subscribed noise reduction callback for selected device');
      this.lastResult = 'Subscribed noise reduction callback';
    } catch (error) {
      this.handleError('subscribeNoiseReductionSetting', error);
    }
  }

  private unsubscribeNoiseReductionSetting(): void {
    if (!this.currentNrCallbackDevice) {
      return;
    }
    try {
      this.effectManager.offNoiseReductionSettingChange(this.currentNrCallbackDevice, this.noiseReductionSettingCallback);
      this.appendLog('Unsubscribed noise reduction callback');
      this.lastResult = 'Unsubscribed noise reduction callback';
    } catch (error) {
      this.handleError('unsubscribeNoiseReductionSetting', error);
      return;
    }
    this.currentNrCallbackDevice = undefined;
  }

  private getSelectedCapturer(): DemoCapturerInfo | undefined {
    return this.liveCapturers.find((item: DemoCapturerInfo) => item.streamId === this.selectedStreamId);
  }

  private getSelectedDevice(): DemoDeviceDescriptor | undefined {
    const capturer = this.getSelectedCapturer();
    if (!capturer || !capturer.deviceDescriptors || capturer.deviceDescriptors.length === 0) {
      return undefined;
    }
    return capturer.deviceDescriptors[0];
  }

  private formatMode(mode: number): string {
    const option = MODE_OPTIONS.find((item: ModeOption) => item.value === mode);
    return option ? option.label : `Unknown(${mode})`;
  }

  private formatDevice(device: DemoDeviceDescriptor | undefined): string {
    if (!device) {
      return 'No input device';
    }
    return `deviceType=${device.deviceType ?? -1}, role=${device.deviceRole ?? -1}, networkId=${device.networkId ?? ''}, name=${device.displayName ?? device.name ?? ''}`;
  }

  private appendLog(message: string): void {
    const now = new Date();
    const time = `${now.getHours()}:${now.getMinutes()}:${now.getSeconds()}`;
    const next = [`[${time}] ${message}`, ...this.logs];
    this.logs = next.slice(0, 20);
    Logger.info(TAG, message);
  }

  private handleError(scene: string, error: Object): void {
    const businessError = error as BusinessError;
    const detail = `${scene} failed, code=${businessError?.code ?? -1}`;
    this.appendLog(detail);
    this.lastResult = detail;
    Logger.error(TAG, `${detail}, message=${businessError?.message ?? 'unknown'}`);
  }
}
