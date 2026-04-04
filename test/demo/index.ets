import audio from '@ohos.multimedia.audio';
import { BusinessError } from '@kit.BasicServicesKit';

interface NoiseReductionModeMenuItem {
  title: string;
  description: string;
  value: number;
}

interface LiveCapturerController {
  start(): Promise<void>;
  stop(): Promise<void>;
  release(): Promise<void>;
}

interface LiveCapturerStreamInfo {
  samplingRate: number;
  channels: number;
  sampleFormat: number;
  encodingType: number;
}

interface LiveCapturerInfo {
  source: number;
  capturerFlags: number;
}

interface PreferredInputDeviceInfo {
  deviceRole: number;
  networkId: string;
}

interface LiveCapturerOptions {
  streamInfo: LiveCapturerStreamInfo;
  capturerInfo: LiveCapturerInfo;
  preferredInputDevice: PreferredInputDeviceInfo;
}

interface AudioStreamCapabilityInfo {
  samplingRate: number;
  encoding: number;
  format: number;
  channels: number;
  channelLayout: number;
}

interface DeviceDescriptorSnapshot {
  readonly deviceRole: number;
  readonly deviceType: number;
  readonly id: number;
  readonly displayName?: string;
  readonly name: string;
  readonly address: string;
  readonly networkId: string;
  readonly dmDeviceType: number;
  readonly model?: string;
  readonly interruptGroupId: number;
  readonly volumeGroupId: number;
  readonly dmDeviceInfo?: string;
  readonly sampleRates: number[];
  readonly channelCounts: number[];
  readonly channelMasks: number[];
  readonly channelIndexMasks: number[];
  readonly encodingTypes: number[];
  readonly spatializationSupported?: boolean;
  readonly highQualityRecordingSupported?: boolean;
  readonly capabilities?: AudioStreamCapabilityInfo[];
}

interface AudioDeviceDescriptorForApi {
  deviceRole: number;
  deviceType: number;
  id: number;
  displayName: string;
  name: string;
  address: string;
  networkId: string;
  dmDeviceType: number;
  model: string;
  interruptGroupId: number;
  volumeGroupId: number;
  dmDeviceInfo: string;
  sampleRates: number[];
  channelCounts: number[];
  channelMasks: number[];
  channelIndexMasks: number[];
  encodingTypes: number[];
  spatializationSupported: boolean;
  highQualityRecordingSupported: boolean;
  capabilities: AudioStreamCapabilityInfo[];
}

interface CapturerChangeInfo {
  readonly clientUid: number;
  readonly streamId: number;
  readonly capturerInfo: LiveCapturerInfo;
  readonly deviceDescriptors: ReadonlyArray<DeviceDescriptorSnapshot>;
}

const LIVE_SOURCE: number = audio.SourceType.SOURCE_TYPE_LIVE;
const LOCAL_NETWORK_ID: string = 'LocalDevice';
const INPUT_DEVICE_ROLE: number = 1;

@Entry
@Component
struct SingleExpandablePanel {
  private audioManager = audio.getAudioManager();
  private streamManager = this.audioManager.getStreamManager();
  private effectManager = this.audioManager.getEffectManager();
  private localLiveCapturer: LiveCapturerController | undefined = undefined;
  private currentLiveInfo: CapturerChangeInfo | undefined = undefined;

  @State isPanelExpand: boolean = true;
  @State menuItems: NoiseReductionModeMenuItem[] = [
    { title: 'Original', description: 'FIDELITY', value: 0 },
    { title: 'Pure Vocals', description: 'PURE_VOCALS', value: 3 },
  ];
  @State selectedMenu: number = 0;
  @State liveStatusText: string = 'Preparing LIVE capturer...';
  @State currentModeText: string = 'Current mode: Unknown';
  @State lastResultText: string = 'Last action: none';
  @State localLiveRunning: boolean = false;

  aboutToAppear(): void {
    void this.initPage();
  }

  aboutToDisappear(): void {
    void this.stopSelfLive();
  }

  private async initPage(): Promise<void> {
    await this.startSelfLive();
    await this.refreshLiveInfo();
  }

  private delay(ms: number): Promise<void> {
    return new Promise((resolve) => {
      setTimeout(() => resolve(), ms);
    });
  }

  private async startSelfLive(): Promise<void> {
    if (this.localLiveCapturer) {
      return;
    }

    try {
      const capturerOptions: LiveCapturerOptions = {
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

      this.localLiveCapturer = await audio.createAudioCapturer(capturerOptions) as LiveCapturerController;
      if (this.localLiveCapturer) {
        await this.localLiveCapturer.start();
      }
      this.localLiveRunning = true;
      this.lastResultText = 'Last action: local LIVE capturer started';
    } catch (error) {
      this.localLiveCapturer = undefined;
      this.localLiveRunning = false;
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

    try {
      await this.localLiveCapturer.release();
    } catch (error) {
      this.handleError('stopSelfLive.release', error);
    }

    this.localLiveCapturer = undefined;
    this.localLiveRunning = false;
  }

  private async refreshLiveInfo(): Promise<void> {
    try {
      await this.delay(200);
      const infos = await this.streamManager.getCurrentAudioCapturerInfoArray() as CapturerChangeInfo[];
      const liveInfo = (infos ?? []).find((item: CapturerChangeInfo) => item.capturerInfo.source === LIVE_SOURCE);
      if (!liveInfo || !liveInfo.deviceDescriptors || liveInfo.deviceDescriptors.length === 0) {
        this.currentLiveInfo = undefined;
        this.liveStatusText = 'No LIVE capturer found';
        this.currentModeText = 'Current mode: Unknown';
        this.lastResultText = 'Last action: please start a LIVE stream first';
        return;
      }

      this.currentLiveInfo = liveInfo;
      const device = liveInfo.deviceDescriptors[0];
      this.liveStatusText =
        `LIVE stream found, uid=${liveInfo.clientUid}, streamId=${liveInfo.streamId}, ` +
        `device=${device.displayName ?? device.name ?? 'unknown'}`;
      await this.loadCurrentMode();
    } catch (error) {
      this.handleError('refreshLiveInfo', error);
    }
  }

  private async loadCurrentMode(): Promise<void> {
    if (!this.currentLiveInfo) {
      return;
    }

    try {
      const device: AudioDeviceDescriptorForApi = this.toAudioDeviceDescriptor(
        this.currentLiveInfo.deviceDescriptors[0]
      );
      const mode = await this.effectManager.getNoiseReductionMode(
        this.currentLiveInfo.clientUid,
        device
      ) as number;
      this.selectedMenu = mode === this.menuItems[1].value ? 1 : 0;
      this.currentModeText = `Current mode: ${this.menuItems[this.selectedMenu].title}`;
      this.lastResultText = 'Last action: getNoiseReductionMode success';
    } catch (error) {
      this.handleError('getNoiseReductionMode', error);
    }
  }

  private async applyMode(index: number): Promise<void> {
    if (!this.currentLiveInfo) {
      this.lastResultText = 'Last action: no LIVE capturer found';
      return;
    }

    try {
      const item = this.menuItems[index];
      const device: AudioDeviceDescriptorForApi = this.toAudioDeviceDescriptor(
        this.currentLiveInfo.deviceDescriptors[0]
      );
      await this.effectManager.setNoiseReductionMode(
        this.currentLiveInfo.clientUid,
        device,
        item.value
      );
      this.selectedMenu = index;
      this.currentModeText = `Current mode: ${item.title}`;
      this.lastResultText = `Last action: setNoiseReductionMode(${item.description}) success`;
    } catch (error) {
      this.handleError('setNoiseReductionMode', error);
    }
  }

  private handleError(scene: string, error: Object): void {
    const businessError = error as BusinessError;
    const code = businessError?.code ?? -1;
    const message = businessError?.message ?? 'unknown';
    this.lastResultText = `Last action: ${scene} failed, code=${code}`;
    console.error(`SingleExpandablePanel ${scene} failed, code=${code}, message=${message}`);
  }

  private toAudioDeviceDescriptor(device: DeviceDescriptorSnapshot): AudioDeviceDescriptorForApi {
    return {
      deviceRole: device.deviceRole,
      deviceType: device.deviceType,
      id: device.id,
      displayName: device.displayName ?? '',
      name: device.name,
      address: device.address,
      networkId: device.networkId,
      dmDeviceType: device.dmDeviceType,
      model: device.model ?? '',
      interruptGroupId: device.interruptGroupId,
      volumeGroupId: device.volumeGroupId,
      dmDeviceInfo: device.dmDeviceInfo ?? '',
      sampleRates: device.sampleRates,
      channelCounts: device.channelCounts,
      channelMasks: device.channelMasks,
      channelIndexMasks: device.channelIndexMasks,
      encodingTypes: device.encodingTypes,
      spatializationSupported: device.spatializationSupported ?? false,
      highQualityRecordingSupported: device.highQualityRecordingSupported ?? false,
      capabilities: device.capabilities ?? [],
    };
  }

  @Builder
  private buildHeader() {
    Row() {
      Text('Noise Reduction Validation')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.Black)
        .layoutWeight(1)

      Button(this.isPanelExpand ? 'Collapse' : 'Expand')
        .height(32)
        .onClick(() => {
          this.isPanelExpand = !this.isPanelExpand;
        })
    }
    .width('100%')
    .padding(12)
    .backgroundColor('#F5F5F5')
    .borderRadius({ topLeft: 12, topRight: 12 })
  }

  @Builder
  private buildStatusArea() {
    Column({ space: 10 }) {
      Text(this.liveStatusText)
        .fontSize(14)
        .fontColor(Color.Black)
        .width('100%')

      Text(`Local LIVE running: ${this.localLiveRunning}`)
        .fontSize(14)
        .fontColor(Color.Black)
        .width('100%')

      Text(this.currentModeText)
        .fontSize(16)
        .fontWeight(FontWeight.Medium)
        .fontColor(Color.Black)
        .width('100%')

      Text(this.lastResultText)
        .fontSize(14)
        .fontColor('#666666')
        .width('100%')

      Row({ space: 8 }) {
        Button('Refresh LIVE Info')
          .layoutWeight(1)
          .onClick(async () => {
            await this.refreshLiveInfo();
          })

        Button(this.localLiveRunning ? 'Restart LIVE' : 'Start LIVE')
          .layoutWeight(1)
          .onClick(async () => {
            await this.stopSelfLive();
            await this.startSelfLive();
            await this.refreshLiveInfo();
          })
      }
      .width('100%')
    }
    .width('100%')
    .padding(12)
    .backgroundColor('#FFFFFF')
  }

  @Builder
  private buildMenuItem(item: NoiseReductionModeMenuItem, index: number, length: number) {
    Row() {
      Column({ space: 2 }) {
        Text(item.title)
          .fontSize(16)
          .fontColor(Color.Black)
          .width('100%')
        Text(item.description)
          .fontSize(12)
          .fontColor('#666666')
          .width('100%')
      }
      .alignItems(HorizontalAlign.Start)
      .layoutWeight(1)

      if (this.selectedMenu === index) {
        Text('OK')
          .fontSize(18)
          .fontColor('#0A59F7')
      }
    }
    .width('100%')
    .padding({ top: 12, bottom: 12 })
    .borderWidth({ bottom: index !== length - 1 ? 1 : 0 })
    .borderColor({ bottom: '#DDDDDD' })
    .onClick(async () => {
      await this.applyMode(index);
    })
  }

  @Builder
  private buildModeMenu() {
    Column() {
      ForEach(this.menuItems, (item: NoiseReductionModeMenuItem, index: number) => {
        this.buildMenuItem(item, index, this.menuItems.length)
      })
    }
    .width('100%')
    .padding({ left: 12, right: 12, bottom: 12 })
    .backgroundColor('#FFFFFF')
    .borderRadius({ bottomLeft: 12, bottomRight: 12 })
  }

  build() {
    Column() {
      Column() {
        this.buildHeader()
        this.buildStatusArea()
        if (this.isPanelExpand) {
          this.buildModeMenu()
        }
      }
      .width('88%')
      .backgroundColor('#FFFFFF')
      .borderRadius(12)
      .shadow({ radius: 16, offsetX: 0, offsetY: 4, color: '#33000000' })
    }
    .width('100%')
    .height('100%')
    .justifyContent(FlexAlign.Center)
    .backgroundColor('#EDEFF2')
  }
}
