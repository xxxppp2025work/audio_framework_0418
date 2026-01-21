import { AudioTrack } from '../../utils/InterfaceInfo';
import { copyMultipleAudioAsset, copyOneAudioAsset } from '../audioWave/AudioWaveCopy';


const TAG: string = 'AudioEditTestApp_AudioEditWaveDialog';

@CustomDialog
export struct AudioEditWaveCopyDialog {
  controller?: CustomDialogController;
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

  // @Link controllerMain?: CustomDialogController;

  build() {
    // 优化后的布局
    Column() {
      // 添加标题增强层次感
      Text('选择复制方式')
        .fontSize(18)
        .fontColor('#333')
        .margin({ top: 16, bottom: 8 })

      // 按钮组使用Grid布局更紧凑
      GridRow() {
        GridCol({ span: { xs: 12 } }) {
          Button('单次复制')
            .width('90%') // 百分比宽度适配容器
            .height(40)
            .backgroundColor('#409EFF')
            .fontColor(Color.White)
            .fontSize(15)
            .margin({ bottom: 12 })
            .stateEffect(true)
            .onClick(() => {
              // 处理单次复制逻辑
              copyOneAudioAsset(this.trackId, this.audioTrackList, this.contextMap,
                this.audioWaves, this.canvasStartXMap, this.canvasWidthMap, this.audioWave, this.settings);
              this.controller?.close();
              // this.controllerMain?.close();
            })
        }

        GridCol({ span: { xs: 12 } }) {
          Button('平铺复制')
            .width('90%')
            .height(40)
            .backgroundColor('#67C23A') // 区分按钮颜色
            .fontColor(Color.White)
            .fontSize(15)
            .margin({ bottom: 12 })
            .stateEffect(true)
            .onClick(() => {
              // 处理平铺复制逻辑
              copyMultipleAudioAsset(this.trackId, this.audioTrackList, this.contextMap,
                this.audioWaves, this.canvasStartXMap, this.canvasWidthMap, this.audioWave, this.settings);
              this.controller?.close();
              // this.controllerMain?.close();
            })
        }
      }
      .padding(8)

      // 添加底部取消按钮
      Divider().strokeWidth(0.5).color('#EEE').margin(8)

      Button('取消')
        .width(120)
        .height(36)
        .backgroundColor(Color.Transparent)
        .fontColor('#606266')
        .fontSize(14)
        .stateEffect(true)
        .onClick(() => {
          this.controller?.close();
        })
        .margin({ bottom: 12 })
    }
    .width('40%')
    .height('60%')
    .backgroundColor('#FFFFFF')
    .borderRadius(16)
    .shadow({
      radius: 12,
      color: '#00000010',
      offsetY: 4
    })
  }
}