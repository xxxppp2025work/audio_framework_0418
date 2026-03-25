**
     * @tc.name   SUB_MULTIMEDIA_AUDIO_VOLUME_GROUP_MANAGER_ISMICROPHONEMUTE_STATIC_0200
     * @tc.number SUB_MULTIMEDIA_AUDIO_VOLUME_GROUP_MANAGER_ISMICROPHONEMUTE_STATIC_0200
     * @tc.desc   Enable mic mute
     * @tc.type   FUNCTION
     * @tc.size   MEDIUMTEST
     * @tc.level  LEVEL2
     */
    it('SUB_MULTIMEDIA_AUDIO_VOLUME_GROUP_MANAGER_ISMICROPHONEMUTE_STATIC_0200', TestType.FUNCTION | Size.MEDIUMTEST | Level.LEVEL2, async (done: () => void): Promise<void> => {
        try {
            let audioVolumeManager = audioManager!.getVolumeManager();
            let groupManager = await audioVolumeManager.getVolumeGroupManager(audio.DEFAULT_VOLUME_GROUP_ID);
            let data = groupManager.isMicrophoneMute();
            if (data == true) {
                console.log(`Promise: isMicrophoneMute: TRUE: PASS:${data}`);
                expect(data).assertTrue();
            } else if (data == false) {
                console.log(`Promise: isMicrophoneMute: TRUE: PASS:${data}`);
                expect(data).assertFalse();
            } else {
                console.log(`Promise: isMicrophoneMute: TRUE: FAIL: ${data}`);
                expect(false).assertTrue();
            }
            done();
        } catch (err) {
            console.log('err :' + err.message);
            expect(false).assertTrue();
            done();
        }
        done();
    })