import { AudioTrack } from '../../utils/InterfaceInfo';
import { copyMultipleAudioAsset, copyOneAudioAsset } from '../audioWave/AudioWaveCopy';
import { AudioEditWaveCopyDialog } from './AudioEditWaveCopyDialog';


const TAG: string = 'AudioEditTestApp_AudioEditWaveDialog';


@CustomDialog
export struct AudioEditWaveDialog {
  audioEditWaveCopyDialog: CustomDialogController | null = new CustomDialogController({
    builder: AudioEditWaveCopyDialog({
      audioTrackList: this.audioTrackList,
      trackId: this.trackId,
      contextMap: this.contextMap,
      // importAudioWaves: this.importAudioWaves,
      audioWaves: this.audioWaves,
      canvasStartXMap: this.canvasStartXMap,
      canvasWidthMap: this.canvasWidthMap,
      audioWave: this.audioWave
    }),
    // alignment: DialogAlignment.Bottom,
    onWillDismiss: (dismissDialogAction: DismissDialogAction) => {
      if (dismissDialogAction.reason == DismissReason.PRESS_BACK) {
        dismissDialogAction.dismiss();
      }
      if (dismissDialogAction.reason == DismissReason.TOUCH_OUTSIDE) {
        dismissDialogAction.dismiss();
      }
    },
    autoCancel: true,
    alignment: DialogAlignment.Center,
    offset: { dx: 0, dy: -20 },
    customStyle: true,
    cornerRadius: 24,
    backgroundColor: "transparent", // 透明背景让内部样式生效
  })
  controller?: CustomDialogController;
  // promptAction: PromptAction = this.getUIContext().getPromptAction();

  @Link audioTrackList: AudioTrack[];
  @Prop trackId: number;
  // 一个音轨中，canvas组件对应的context，key是起始时间(ms)
  @Link contextMap: Map<string, CanvasRenderingContext2D>;
  // 导入音频的音频波
  // @Link importAudioWaves: string[];
  // 导入音频的音频波;
  @Link audioWaves: Array<[string, string[]]>;
  // 一个音轨中存放的canvas对应的起始位置，key是起始时间(ms)，value是距离值
  @Link canvasStartXMap: Map<string, number>;
  // 一个音轨中存放的canvas对应的宽度，key是起始时间(ms)，value是宽度
  @Link canvasWidthMap: Map<string, number>;
  @Prop audioWave: [string, string[]];
  private settings: RenderingContextSettings = new RenderingContextSettings(true);

  build() {
    // 使用Flex作为根容器实现响应式布局
    Flex({
      direction: FlexDirection.Row,
      justifyContent: FlexAlign.SpaceEvenly,
      wrap: FlexWrap.Wrap
    }) {
      Button('复制')
        .onClick(() => {
          if (this.audioEditWaveCopyDialog != null) {
            this.controller?.close();
            this.audioEditWaveCopyDialog.open();
          }
        })
        // .bindContextMenu(this.CopyMenu, ResponseType.LongPress)
        .width(140)
        .height(48)
        .borderRadius(24) // 大圆角设计
        .backgroundColor('#409EFF')
        .fontColor(Color.White)
        .fontSize(16)
        .stateEffect(true) // 启用按压态反馈
        .margin(12)

      Button('关闭弹窗')
        .onClick(() => {
          if (this.controller != undefined) {
            this.controller.close();
          }
        })
        .width(140)
        .height(48)
        .borderRadius(24)
        .backgroundColor('#F56C6C')
        .fontColor(Color.White)
        .fontSize(16)
        .stateEffect(true)
        .margin(12)
    }
    .padding(24)
    .borderRadius(40) // 更大圆角提升柔和度
    .backgroundColor(Color.White)
    .shadow({
      radius: 16,
      color: '#00000020', // 半透明阴影
      offsetX: 0,
      offsetY: 6
    })
    .width('60%') // 相对宽度适配不同设备
    .margin({ top: 30, bottom: 30 })
  }

  @Builder
  CopyMenu() {
    Menu() {
      MenuItem({ content: '复制一次' })
        .onClick(() => {
          // 处理单次复制逻辑
          copyOneAudioAsset(this.trackId, this.audioTrackList, this.contextMap,
            this.audioWaves, this.canvasStartXMap, this.canvasWidthMap, this.audioWave, this.settings);
          this.controller?.close();
        });
      MenuItem({ content: '平铺复制' }).onClick(() => {
        // 处理平铺复制逻辑
        copyMultipleAudioAsset(this.trackId, this.audioTrackList, this.contextMap,
          this.audioWaves, this.canvasStartXMap, this.canvasWidthMap, this.audioWave, this.settings);
        this.controller?.close();
      });
    }
  }
}
