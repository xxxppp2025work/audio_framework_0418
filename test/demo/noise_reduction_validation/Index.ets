/*
 * Minimal standalone demo for validating the LIVE noise reduction flow.
 *
 * What this page verifies:
 * 1. Whether SOURCE_TYPE_LIVE is reported as supported on the current device.
 * 2. Whether a LIVE capturer can be detected from current capturer snapshots.
 * 3. Whether getNoiseReductionMode / setNoiseReductionMode work for the selected LIVE stream.
 *
 * Notes:
 * 1. Noise reduction EffectManager APIs are usually protected by system permission.
 *    On a normal app build, query/set calls may fail with a permission error.
 * 2. This page can start a local SOURCE_TYPE_LIVE capturer to make validation easier.
 */

import audio from '@ohos.multimedia.audio';
import { BusinessError } from '@kit.BasicServicesKit';

const LOCAL_NETWORK_ID: string = 'LocalDevice';
const INPUT_DEVICE_ROLE: number = 1;
const LIVE_SOURCE: number = audio.SourceType.SOURCE_TYPE_LIVE;

const MODE_OPTIONS: Array<{ value: number; label: string }> = [
  { value: 0, label: 'Fidelity' },
  { value: 1, label: 'Wind Noise Cancel' },
  { value: 2, label: 'Balanced' },
  { value: 3, label: 'Pure Vocals' },
];

@Entry
@Component
struct Index {
  private audioManager = audio.getAudioManager();
  private streamManager = this.audioManager.getStreamManager();
  private effectManager = this.audioManager.getEffectManager();
  private liveCapturer: any = undefined;

  @State supportFlagText: string = 'Unknown';
  @State currentModeText: string = 'N/A';
  @State lastResult: string = 'No action yet';
  @State liveRunning: boolean = false;
  @State selectedStreamId: number = -1;
  @State liveInfos: any[] = [];
  @State logs: string[] = [];

  aboutToAppear(): void {
    this.refreshSupportFlag();
    this.refreshLiveSnapshot();
  }

  aboutToDisappear(): void {
    this.stopSelfLive();
  }

  build() {
    Scroll() {
      Column({ space: 12 }) {
        Text('Minimal NR Validation')
          .fontSize(26)
          .fontWeight(FontWeight.Bold)
          .fontColor(Color.White)
          .width('100%')
          .textAlign(TextAlign.Center)

        Text('Use this page to verify SOURCE_TYPE_LIVE detection and noise reduction set/get flow.')
          .fontSize(14)
          .fontColor('#D8D8D8')
          .width('100%')

        this.statusCard()
        this.actionCard()
        this.liveListCard()
        this.modeCard()
        this.logCard()
      }
      .padding(16)
      .width('100%')
      .backgroundColor('#16181C')
    }
    .width('100%')
    .height('100%')
    .backgroundColor('#16181C')
  }

  @Builder
  private statusCard() {
    Column({ space: 6 }) {
      Text('Status')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')
      Text(`LIVE intelligent NR support: ${this.supportFlagText}`)
        .fontColor('#F0F0F0')
        .width('100%')
      Text(`Self LIVE capturer running: ${this.liveRunning}`)
        .fontColor('#F0F0F0')
        .width('100%')
      Text(`Selected streamId: ${this.selectedStreamId}`)
        .fontColor('#F0F0F0')
        .width('100%')
      Text(`Current mode: ${this.currentModeText}`)
        .fontColor('#F0F0F0')
        .width('100%')
      Text(`Last result: ${this.lastResult}`)
        .fontColor('#9FD4FF')
        .width('100%')
    }
    .padding(16)
    .borderRadius(16)
    .backgroundColor('#252A31')
    .width('100%')
  }

  @Builder
  private actionCard() {
    Column({ space: 8 }) {
      Text('Actions')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')

      Row({ space: 8 }) {
        Button('Refresh Support')
          .width('48%')
          .onClick(() => {
            this.refreshSupportFlag();
          })
        Button('Refresh LIVE Snapshot')
          .width('48%')
          .onClick(async () => {
            await this.refreshLiveSnapshot();
          })
      }
      .width('100%')

      Row({ space: 8 }) {
        Button(this.liveRunning ? 'Stop Self LIVE' : 'Start Self LIVE')
          .width('48%')
          .onClick(async () => {
            if (this.liveRunning) {
              await this.stopSelfLive();
            } else {
              await this.startSelfLive();
            }
          })
        Button('Query Current Mode')
          .width('48%')
          .onClick(() => {
            this.queryCurrentMode();
          })
      }
      .width('100%')
    }
    .padding(16)
    .borderRadius(16)
    .backgroundColor('#252A31')
    .width('100%')
  }

  @Builder
  private liveListCard() {
    Column({ space: 8 }) {
      Text('Detected LIVE Streams')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')

      if (this.liveInfos.length === 0) {
        Text('No SOURCE_TYPE_LIVE stream found. Start the self LIVE capturer or use an external LIVE app.')
          .fontColor('#F0F0F0')
          .width('100%')
      } else {
        ForEach(this.liveInfos, (item: any) => {
          Column({ space: 4 }) {
            Text(`streamId=${item.streamId} uid=${item.clientUid} state=${item.capturerState}`)
              .fontColor(Color.White)
              .width('100%')
            Text(this.formatDevice(item.deviceDescriptors?.[0]))
              .fontColor('#CECECE')
              .width('100%')
            Button(this.selectedStreamId === item.streamId ? 'Selected' : 'Select')
              .width(120)
              .onClick(() => {
                this.selectedStreamId = item.streamId;
                this.currentModeText = 'N/A';
                this.pushLog(`Selected LIVE stream ${item.streamId}`);
              })
          }
          .padding(12)
          .borderRadius(12)
          .backgroundColor(this.selectedStreamId === item.streamId ? '#355171' : '#30353C')
          .width('100%')
        }, (item: any) => `${item.streamId}_${item.clientUid}`)
      }
    }
    .padding(16)
    .borderRadius(16)
    .backgroundColor('#252A31')
    .width('100%')
  }

  @Builder
  private modeCard() {
    Column({ space: 8 }) {
      Text('Set Mode')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')

      ForEach(MODE_OPTIONS, (item: { value: number; label: string }) => {
        Button(`Set ${item.label}`)
          .width('100%')
          .onClick(() => {
            this.setMode(item.value);
          })
      }, (item: { value: number; label: string }) => `${item.value}`)
    }
    .padding(16)
    .borderRadius(16)
    .backgroundColor('#252A31')
    .width('100%')
  }

  @Builder
  private logCard() {
    Column({ space: 8 }) {
      Text('Logs')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.White)
        .width('100%')

      ForEach(this.logs, (item: string, index: number) => {
        Text(item)
          .fontSize(12)
          .fontColor('#D8D8D8')
          .width('100%')
      }, (item: string, index: number) => `${index}_${item}`)
    }
    .padding(16)
    .borderRadius(16)
    .backgroundColor('#252A31')
    .width('100%')
  }

  private refreshSupportFlag(): void {
    try {
      const supported = this.streamManager.isIntelligentNoiseReductionEnabledForCurrentDevice(LIVE_SOURCE) as boolean;
      this.supportFlagText = `${supported}`;
      this.lastResult = `LIVE support flag=${supported}`;
      this.pushLog(this.lastResult);
    } catch (error) {
      this.handleError('refreshSupportFlag', error);
    }
  }

  private async refreshLiveSnapshot(): Promise<void> {
    try {
      const infos = await this.streamManager.getCurrentAudioCapturerInfoArray() as any[];
      const liveInfos = (infos ?? []).filter((item: any) => item?.capturerInfo?.source === LIVE_SOURCE);
      this.liveInfos = liveInfos;
      if (liveInfos.length === 0) {
        this.selectedStreamId = -1;
      } else if (!liveInfos.some((item: any) => item.streamId === this.selectedStreamId)) {
        this.selectedStreamId = liveInfos[0].streamId;
      }
      this.lastResult = `LIVE snapshot count=${liveInfos.length}`;
      this.pushLog(this.lastResult);
    } catch (error) {
      this.handleError('refreshLiveSnapshot', error);
    }
  }

  private async startSelfLive(): Promise<void> {
    if (this.liveCapturer) {
      return;
    }

    try {
      const options = {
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

      this.liveCapturer = await audio.createAudioCapturer(options);
      if (typeof this.liveCapturer.start === 'function') {
        await this.liveCapturer.start();
      }
      this.liveRunning = true;
      this.lastResult = 'Self LIVE capturer started';
      this.pushLog(this.lastResult);
      await this.refreshLiveSnapshot();
    } catch (error) {
      this.liveCapturer = undefined;
      this.liveRunning = false;
      this.handleError('startSelfLive', error);
    }
  }

  private async stopSelfLive(): Promise<void> {
    if (!this.liveCapturer) {
      this.liveRunning = false;
      return;
    }

    try {
      if (typeof this.liveCapturer.stop === 'function') {
        await this.liveCapturer.stop();
      }
    } catch (error) {
      this.handleError('stopSelfLive.stop', error);
    }

    try {
      if (typeof this.liveCapturer.release === 'function') {
        await this.liveCapturer.release();
      }
    } catch (error) {
      this.handleError('stopSelfLive.release', error);
    }

    this.liveCapturer = undefined;
    this.liveRunning = false;
    this.lastResult = 'Self LIVE capturer stopped';
    this.pushLog(this.lastResult);
    await this.refreshLiveSnapshot();
  }

  private queryCurrentMode(): void {
    const liveInfo = this.getSelectedLiveInfo();
    const device = this.getSelectedDevice();
    if (!liveInfo || !device) {
      this.lastResult = 'No LIVE stream selected';
      return;
    }

    try {
      const mode = this.effectManager.getNoiseReductionMode(liveInfo.clientUid, device) as number;
      this.currentModeText = this.formatMode(mode);
      this.lastResult = `Current mode=${this.currentModeText}`;
      this.pushLog(this.lastResult);
    } catch (error) {
      this.handleError('queryCurrentMode', error);
    }
  }

  private setMode(mode: number): void {
    const liveInfo = this.getSelectedLiveInfo();
    const device = this.getSelectedDevice();
    if (!liveInfo || !device) {
      this.lastResult = 'No LIVE stream selected';
      return;
    }

    try {
      this.effectManager.setNoiseReductionMode(liveInfo.clientUid, device, mode);
      this.currentModeText = this.formatMode(mode);
      this.lastResult = `Set mode=${this.currentModeText}`;
      this.pushLog(`set mode for uid=${liveInfo.clientUid}: ${this.currentModeText}`);
    } catch (error) {
      this.handleError(`setMode.${mode}`, error);
    }
  }

  private getSelectedLiveInfo(): any | undefined {
    return this.liveInfos.find((item: any) => item.streamId === this.selectedStreamId);
  }

  private getSelectedDevice(): any | undefined {
    const liveInfo = this.getSelectedLiveInfo();
    if (!liveInfo || !liveInfo.deviceDescriptors || liveInfo.deviceDescriptors.length === 0) {
      return undefined;
    }
    return liveInfo.deviceDescriptors[0];
  }

  private formatMode(mode: number): string {
    const item = MODE_OPTIONS.find((option: { value: number; label: string }) => option.value === mode);
    return item ? item.label : `Unknown(${mode})`;
  }

  private formatDevice(device: any): string {
    if (!device) {
      return 'No input device';
    }
    return `deviceType=${device.deviceType ?? -1}, role=${device.deviceRole ?? -1}, networkId=${device.networkId ?? ''}, name=${device.displayName ?? device.name ?? ''}`;
  }

  private pushLog(message: string): void {
    const now = new Date();
    const time = `${now.getHours()}:${now.getMinutes()}:${now.getSeconds()}`;
    this.logs = [`[${time}] ${message}`, ...this.logs].slice(0, 20);
    console.info(`${TAG}: ${message}`);
  }

  private handleError(scene: string, error: Object): void {
    const businessError = error as BusinessError;
    const detail = `${scene} failed, code=${businessError?.code ?? -1}`;
    this.lastResult = detail;
    this.pushLog(detail);
    console.error(`${TAG}: ${detail}, message=${businessError?.message ?? 'unknown'}`);
  }
}
