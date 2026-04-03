/*
 * Minimal UIAbility for the standalone noise reduction validation demo.
 */

import { AbilityConstant, ConfigurationConstant, UIAbility, Want, abilityAccessCtrl } from '@kit.AbilityKit';
import { hilog } from '@kit.PerformanceAnalysisKit';
import { window } from '@kit.ArkUI';
import { BusinessError } from '@kit.BasicServicesKit';

const DOMAIN = 0x0000;
const TAG = 'NrValidationAbility';

export default class MainAbility extends UIAbility {
  onCreate(want: Want, launchParam: AbilityConstant.LaunchParam): void {
    try {
      this.context.getApplicationContext().setColorMode(ConfigurationConstant.ColorMode.COLOR_MODE_NOT_SET);
    } catch (error) {
      hilog.error(DOMAIN, TAG, 'setColorMode failed: %{public}s', JSON.stringify(error));
    }
  }

  onWindowStageCreate(windowStage: window.WindowStage): void {
    const atManager = abilityAccessCtrl.createAtManager();
    const permissions = [
      'ohos.permission.READ_AUDIO',
      'ohos.permission.WRITE_AUDIO',
      'ohos.permission.MICROPHONE'
    ];

    permissions.forEach((permission: string) => {
      atManager.requestPermissionsFromUser(this.context, [permission]).catch((error: BusinessError) => {
        hilog.error(DOMAIN, TAG, 'requestPermissionsFromUser failed: %{public}s', error.message);
      });
    });

    windowStage.loadContent('pages/Index', (error) => {
      if (error.code) {
        hilog.error(DOMAIN, TAG, 'loadContent failed: %{public}s', JSON.stringify(error));
      }
    });
  }
}
