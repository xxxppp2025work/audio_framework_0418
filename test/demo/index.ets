import audio from '@ohos.multimedia.audio';
import abilityAccessCtrl from '@ohos.abilityAccessCtrl';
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
  private audioManager = audio.getAudioManager();
  private streamManager = this.audioManager.getStreamManager();
  private effectManager = this.audioManager.getEffectManager();
  private atManager = abilityAccessCtrl.createAtManager();
  private localLiveCapturer: audio.AudioCapturer | null | undefined = undefined;
  private currentLiveInfo: Readonly<audio.AudioCapturerChangeInfo> | undefined = undefined;

  @State isPanelExpand: boolean = true;
  @State menuItems: NoiseReductionModeMenuItem[] = [
    { title: '原声', description: '保真模式', value: NR_MODE_FIDELITY },
    { title: '纯净人声', description: '人声增强模式', value: NR_MODE_PURE_VOCALS },
  ];
  @State selectedMenu: number = 0;
  @State liveStatusText: string = '正在准备直播录音流...';
  @State currentModeText: string = '当前档位：未知';
  @State lastResultText: string = '最近操作：无';
  @State localLiveRunning: boolean = false;

  aboutToAppear(): void {
    void this.initPage();
  }

  aboutToDisappear(): void {
    void this.stopSelfLive();
  }

  private async initPage(): Promise<void> {
    const granted: boolean = await this.requestMicrophonePermission();
    if (!granted) {
      this.liveStatusText = '麦克风权限未授权';
      this.currentModeText = '当前档位：未知';
      this.lastResultText = '最近操作：请先授予麦克风权限';
      console.info(`${LOG_TAG} requestMicrophonePermission denied`);
      return;
    }
    await this.startSelfLive();
    await this.refreshLiveInfo();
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
      const streamInfo: audio.AudioStreamInfo = {
          samplingRate: audio.AudioSamplingRate.SAMPLE_RATE_48000,
          channels: audio.AudioChannel.CHANNEL_2,
          sampleFormat: audio.AudioSampleFormat.SAMPLE_FORMAT_S16LE,
          encodingType: audio.AudioEncodingType.ENCODING_TYPE_RAW
      };
      const capturerInfo: audio.AudioCapturerInfo = {
          source: audio.SourceType.SOURCE_TYPE_LIVE,
          capturerFlags: 0
      };
      const capturerOptions: audio.AudioCapturerOptions = {
        streamInfo: streamInfo,
        capturerInfo: capturerInfo
      };

      this.localLiveCapturer = await audio.createAudioCapturer(capturerOptions);
      if (this.localLiveCapturer) {
        await this.localLiveCapturer.start();
      }
      this.localLiveRunning = true;
      this.lastResultText = '最近操作：本地直播录音流已启动';
      console.info(
        `${LOG_TAG} startSelfLive success, source=${audio.SourceType.SOURCE_TYPE_LIVE}, running=${this.localLiveRunning}`
      );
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
      const infos: audio.AudioCapturerChangeInfoArray = await this.streamManager.getCurrentAudioCapturerInfoArray();
      const liveInfo: Readonly<audio.AudioCapturerChangeInfo> | undefined =
        infos.find((item: Readonly<audio.AudioCapturerChangeInfo>) => item.capturerInfo.source === LIVE_SOURCE);
      if (!liveInfo || !liveInfo.deviceDescriptors || liveInfo.deviceDescriptors.length === 0) {
        this.currentLiveInfo = undefined;
        this.liveStatusText = '未发现直播录音流';
        this.currentModeText = '当前档位：未知';
        this.lastResultText = '最近操作：请先启动直播录音流';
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
      const mode: audio.NoiseReductionMode = await this.effectManager.getNoiseReductionMode(
        this.currentLiveInfo.clientUid,
        this.currentLiveInfo.deviceDescriptors[0]
      );
      this.selectedMenu = mode === this.menuItems[1].value ? 1 : 0;
      this.currentModeText = `当前档位：${this.menuItems[this.selectedMenu].title}`;
      this.lastResultText = '最近操作：查询降噪档位成功';
      console.info(
        `${LOG_TAG} getNoiseReductionMode success, uid=${this.currentLiveInfo.clientUid}, ` +
        `mode=${mode}, title=${this.menuItems[this.selectedMenu].title}`
      );
    } catch (error) {
      this.handleError('getNoiseReductionMode', error);
    }
  }

  private async applyMode(index: number): Promise<void> {
    if (!this.currentLiveInfo) {
      this.lastResultText = '最近操作：未发现直播录音流';
      return;
    }

    try {
      const item = this.menuItems[index];
      await this.effectManager.setNoiseReductionMode(
        this.currentLiveInfo.clientUid,
        this.currentLiveInfo.deviceDescriptors[0],
        item.value
      );
      this.selectedMenu = index;
      this.currentModeText = `当前档位：${item.title}`;
      this.lastResultText = `最近操作：设置${item.title}成功`;
      console.info(
        `${LOG_TAG} setNoiseReductionMode success, uid=${this.currentLiveInfo.clientUid}, ` +
        `mode=${item.value}, title=${item.title}`
      );
    } catch (error) {
      this.handleError('setNoiseReductionMode', error);
    }
  }

  private handleError(scene: string, error: Object): void {
    const businessError = error as BusinessError;
    const code = businessError?.code ?? -1;
    const message = businessError?.message ?? '未知错误';
    this.lastResultText = `最近操作：${scene}失败，错误码=${code}`;
    console.error(`SingleExpandablePanel ${scene} failed, code=${code}, message=${message}`);
  }

  @Builder
  private buildHeader() {
    Row() {
      Text('降噪验证页面')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor(Color.Black)
        .layoutWeight(1)

      Button(this.isPanelExpand ? '收起' : '展开')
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

      Text(`本地直播录音流状态：${this.localLiveRunning ? '运行中' : '未运行'}`)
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
        Button('刷新直播流信息')
          .layoutWeight(1)
          .onClick(async () => {
            await this.refreshLiveInfo();
          })

        Button(this.localLiveRunning ? '重启直播流' : '启动直播流')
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
        Text('已选')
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
