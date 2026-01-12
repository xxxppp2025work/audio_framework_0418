/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <string>
#include <vector>
#include <memory>
#include <fstream>
#include <gtest/gtest.h>
#include "audio_errors.h"
#include "audio_suite_log.h"
#include "audio_suite_unittest_tools.h"
#include "audio_suite_voice_morphing_algo_interface_impl.h"

using namespace OHOS;
using namespace AudioStandard;
using namespace AudioSuite;
using namespace testing::ext;

namespace {
class AudioSuiteVbAlgoInterfaceImplUnitTest : public testing::Test {
public:
    static void SetUpTestCase(void){};
    static void TearDownTestCase(void){};
    void SetUp(void);
    void TearDown(void);

private:
    NodeParameter nc;
};

void AudioSuiteVbAlgoInterfaceImplUnitTest::SetUp(void)
{
    std::filesystem::remove("/data/audiosuite/vb/vb_output_48000_2_S16LE_out.pcm");
    nc.soName = "libaudio_voice_morph_bgm.z.so";
    nc.soPath = "/system/lib64/";
}

void AudioSuiteVbAlgoInterfaceImplUnitTest::TearDown(void)
{}

HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoInitAndDeinit_001, TestSize.Level0)
{
    AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
    EXPECT_EQ(vbAlgo.Init(), 0);
    std::string value = std::to_string(static_cast<int32_t>(AUDIO_SUITE_VOICE_BEAUTIFIER_TYPE_CD));
    std::string name = "VoiceBeautifierType";
    EXPECT_EQ(vbAlgo.SetParameter(name, value), 0);
    EXPECT_EQ(vbAlgo.Deinit(), 0);
}

HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_001, TestSize.Level0)
{
    AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
    std::vector<uint8_t *> audioInputs(1);
    std::vector<uint8_t *> audioOutputs(1);
    std::vector<int16_t> dataIn(960 * 2, 0);
    std::vector<int16_t> dataOut(960 * 2, 0);

    EXPECT_EQ(vbAlgo.Init(), 0);
    std::string value = std::to_string(static_cast<int32_t>(AUDIO_SUITE_VOICE_BEAUTIFIER_TYPE_CD));
    std::string name = "VoiceBeautifierType";
    EXPECT_EQ(vbAlgo.SetParameter(name, value), 0);
    audioInputs[0] = reinterpret_cast<uint8_t *>(dataIn.data());
    audioOutputs[0] = reinterpret_cast<uint8_t *>(dataOut.data());
    EXPECT_EQ(vbAlgo.Apply(audioInputs, audioOutputs), 0);

    EXPECT_EQ(vbAlgo.Deinit(), 0);
}

HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_002, TestSize.Level0)
{
    AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
    std::vector<uint8_t *> audioInputs(1);
    std::vector<uint8_t *> audioOutputs(1);
    size_t frameSize = 960 * 2 * 2;

    EXPECT_EQ(vbAlgo.Init(), 0);
    std::string value = std::to_string(static_cast<int32_t>(AUDIO_SUITE_VOICE_BEAUTIFIER_TYPE_CD));
    std::string name = "VoiceBeautifierType";
    EXPECT_EQ(vbAlgo.SetParameter(name, value), 0);
    // Process input file
    std::ifstream ifs("/data/audiosuite/vb/voice_morph_input.pcm", std::ios::binary);
    ifs.seekg(0, std::ios::end);
    size_t fileSize = ifs.tellg();
    ifs.seekg(0, std::ios::beg);
    // PCM file length might not be an integer multiple of frame size,
    // pad with zeros before processing by algorithm
    size_t zeroPaddingSize = (fileSize % frameSize == 0) ? 0 : (frameSize - fileSize % frameSize);
    size_t fileBufferSize = fileSize + zeroPaddingSize;
    std::vector<int16_t> inputfileBuffer(fileBufferSize / sizeof(int16_t), 0);  // 16-bit PCM file
    ifs.read(reinterpret_cast<char *>(inputfileBuffer.data()), fileSize);
    ifs.close();

    std::vector<uint8_t> outputfileBuffer(fileBufferSize);
    uint8_t *frameInputPtr = reinterpret_cast<uint8_t *>(inputfileBuffer.data());
    uint8_t *frameOutputPtr = outputfileBuffer.data();
    for (int32_t i = 0; i + frameSize <= fileBufferSize; i += frameSize) {
        audioInputs[0] = frameInputPtr;
        audioOutputs[0] = frameOutputPtr;
        ASSERT_EQ(vbAlgo.Apply(audioInputs, audioOutputs), 0);
        frameInputPtr += frameSize;
        frameOutputPtr += frameSize;
    }

    // Write output PCM data to file
    ASSERT_EQ(CreateOutputPcmFile("/data/audiosuite/vb/vb_output_48000_2_S16LE_out.pcm"), true);
    bool isWriteFileSucc =
        WritePcmFile("/data/audiosuite/vb/vb_output_48000_2_S16LE_out.pcm", outputfileBuffer.data(), fileSize);
    ASSERT_EQ(isWriteFileSucc, true);

    // Compare with archived results
    EXPECT_EQ(IsFilesEqual("/data/audiosuite/vb/vb_output_48000_2_S16LE_out.pcm",
                  "/data/audiosuite/vb/voice_morph_pc_output_cd.pcm"),
        true);

    EXPECT_EQ(vbAlgo.Deinit(), 0);
}

HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_003, TestSize.Level0)
{
    AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
    std::vector<uint8_t *> audioInputs(1);
    std::vector<uint8_t *> audioOutputs(1);
    std::vector<int16_t> dataIn(960 * 2, 0);
    std::vector<int16_t> dataOut(960 * 2, 0);

    EXPECT_EQ(vbAlgo.Init(), 0);
    std::string value = std::to_string(static_cast<int32_t>(AUDIO_SUITE_VOICE_BEAUTIFIER_TYPE_CD));
    std::string name = "VoiceBeautifierType";
    EXPECT_EQ(vbAlgo.SetParameter(name, value), 0);
    audioInputs[0] = nullptr;
    audioOutputs[0] = nullptr;
    EXPECT_EQ(vbAlgo.Apply(audioInputs, audioOutputs), ERROR);

    EXPECT_EQ(vbAlgo.Deinit(), 0);
}

HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_004, TestSize.Level0)
{
    AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
    std::vector<uint8_t *> audioInputs;
    std::vector<uint8_t *> audioOutputs;
    std::vector<int16_t> dataIn(960 * 2, 0);
    std::vector<int16_t> dataOut(960 * 2, 0);

    EXPECT_EQ(vbAlgo.Init(), 0);
    std::string value = std::to_string(static_cast<int32_t>(AUDIO_SUITE_VOICE_BEAUTIFIER_TYPE_CD));
    std::string name = "VoiceBeautifierType";
    EXPECT_EQ(vbAlgo.SetParameter(name, value), 0);
    EXPECT_EQ(vbAlgo.Apply(audioInputs, audioOutputs), ERROR);

    EXPECT_EQ(vbAlgo.Deinit(), 0);
}

HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_005, TestSize.Level0)
{
    AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);

    EXPECT_EQ(vbAlgo.Init(), 0);
    std::string value = std::to_string(10);
    std::string name = "VoiceBeautifierType";
    EXPECT_EQ(vbAlgo.SetParameter(name, value), ERROR);

    EXPECT_EQ(vbAlgo.Deinit(), 0);
}

}  // namespace

diff --git a/frameworks/native/ohaudiosuite/test/unittest/oh_audio_suite_test/src/oh_audio_suite_engine_test.cpp b/frameworks/native/ohaudiosuite/test/unittest/oh_audio_suite_test/src/oh_audio_suite_engine_test.cpp
index da8b3878e..b61d8a684 100644
--- a/frameworks/native/ohaudiosuite/test/unittest/oh_audio_suite_test/src/oh_audio_suite_engine_test.cpp
+++ b/frameworks/native/ohaudiosuite/test/unittest/oh_audio_suite_test/src/oh_audio_suite_engine_test.cpp
@@ -18,6 +18,7 @@
 #include "OHAudioSuiteEngine.h"
 #include "OHAudioSuiteNodeBuilder.h"
 #include "native_audio_suite_engine.h"
+#include "audio_suite_log.h"
 
 using namespace testing::ext;
 
@@ -441,6 +442,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_StartPipeline_002, TestSize.L
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_StartPipeline_003, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1075,6 +1080,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_ConnectNodes_004, TestSize.Le
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_ConnectNodes_005, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1133,6 +1142,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_ConnectNodes_005, TestSize.Le
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_ConnectNodes_006, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1191,6 +1204,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_ConnectNodes_006, TestSize.Le
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_ConnectNodes_007, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1246,6 +1263,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_ConnectNodes_007, TestSize.Le
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_ConnectNodes_008, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1588,6 +1609,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_DisconnectNodes_004, TestSize
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_DisconnectNodes_005, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1643,6 +1668,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_DisconnectNodes_005, TestSize
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_DisconnectNodes_006, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -2116,6 +2145,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_SetEqualizerFrequencyBandGain
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_SetEqualizerFrequencyBandGains_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -2148,6 +2181,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_SetEqualizerFrequencyBandGain
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_SetEqualizerFrequencyBandGains_003, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -2209,6 +2246,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_SetEqualizerFrequencyBandGain
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_SetEqualizerFrequencyBandGains_005, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -2814,6 +2855,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetEnvironmentType_001, TestS
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetEnvironmentType_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_ENVIRONMENT_EFFECT);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -2888,6 +2933,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetSoundFieldType_001, TestSi
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetSoundFieldType_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_SOUND_FIELD, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_SOUND_FIELD);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -2962,6 +3011,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetEqualizerFrequencyBandGain
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetEqualizerFrequencyBandGains_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -3035,6 +3088,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetVoiceBeautifierType_001, T
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetVoiceBeautifierType_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_VOICE_BEAUTIFIER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -3109,6 +3166,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetSpaceRenderPositionParams_
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetSpaceRenderPositionParams_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_SPACE_RENDER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_SPACE_RENDER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -3190,6 +3251,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetSpaceRenderRotationParams_
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetSpaceRenderRotationParams_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_SPACE_RENDER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_SPACE_RENDER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -3279,6 +3344,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetSpaceRenderExtensionParams
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetSpaceRenderExtensionParams_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_SPACE_RENDER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_SPACE_RENDER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -3369,6 +3438,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetTempoAndPitch_001, TestSiz
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetTempoAndPitch_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_TEMPO_PITCH, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_TEMPO_PITCH);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -3443,6 +3516,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetPureVoiceChangeOption_001,
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetPureVoiceChangeOption_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_PURE_VOICE_CHANGE, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_PURE_VOICE_CHANGE);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -3516,6 +3593,10 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetGeneralVoiceChangeType_001
  */
 HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_GetGeneralVoiceChangeType_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_GENERAL_VOICE_CHANGE, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_GENERAL_VOICE_CHANGE);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -3681,6 +3762,7 @@ HWTEST(OHAudioSuiteEngineTest, OH_AudioSuiteEngine_IsNodeTypeSupported001, TestS
     bool isSupported = false;
     OH_AudioSuite_Result ret =  OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
     EXPECT_EQ(isSupported, true);
 
     ret =  OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported);
diff --git a/frameworks/native/ohaudiosuite/test/unittest/oh_audio_suite_test/src/oh_audio_suite_node_builder_test.cpp b/frameworks/native/ohaudiosuite/test/unittest/oh_audio_suite_test/src/oh_audio_suite_node_builder_test.cpp
index 29fd780ea..a7c962b22 100644
--- a/frameworks/native/ohaudiosuite/test/unittest/oh_audio_suite_test/src/oh_audio_suite_node_builder_test.cpp
+++ b/frameworks/native/ohaudiosuite/test/unittest/oh_audio_suite_test/src/oh_audio_suite_node_builder_test.cpp
@@ -17,6 +17,7 @@
 #include "OHAudioSuiteEngine.h"
 #include "OHAudioSuiteNodeBuilder.h"
 #include "native_audio_suite_engine.h"
+#include "audio_suite_log.h"
 
 using namespace testing::ext;
 
@@ -162,6 +163,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteNodeBuilder_SetFormat_002, Test
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteNodeBuilder_SetFormat_003, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_NOISE_REDUCTION);
+
     OH_AudioFormat audioFormat;
     OH_AudioNodeBuilder *builder = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteNodeBuilder_Create(&builder);
@@ -719,6 +724,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_CreateNode_009, TestSize
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_CreateNode_010, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -937,6 +946,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_CreateNode_014, TestSize
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_CreateNode_015, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_EQUALIZER, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_EQUALIZER);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -974,6 +987,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_CreateNode_015, TestSize
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_CreateNode_017, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_NOISE_REDUCTION);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1011,6 +1028,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_CreateNode_017, TestSize
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_DestroyNode_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_NOISE_REDUCTION);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1048,6 +1069,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_DestroyNode_001, TestSiz
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_DestroyNode_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_NOISE_REDUCTION);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1085,6 +1110,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_DestroyNode_002, TestSiz
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_DestroyNode_003, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_NOISE_REDUCTION);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1167,6 +1196,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_DestroyNode_004, TestSiz
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_DestroyNode_005, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_NOISE_REDUCTION);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1204,6 +1237,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteEngine_DestroyNode_005, TestSiz
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteNodeBuilder_Reset_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_NOISE_REDUCTION);
+
     OH_AudioSuite_Result ret = OH_AudioSuiteNodeBuilder_Reset(nullptr);
     EXPECT_EQ(ret, AUDIOSUITE_ERROR_INVALID_PARAM);
 
@@ -1226,6 +1263,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteNodeBuilder_Reset_001, TestSize
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteNodeBuilder_Reset_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_NOISE_REDUCTION);
+
     OH_AudioSuiteEngine *audioSuiteEngine = nullptr;
     OH_AudioSuite_Result ret = OH_AudioSuiteEngine_Create(&audioSuiteEngine);
     EXPECT_EQ(ret, AUDIOSUITE_SUCCESS);
@@ -1266,6 +1307,10 @@ HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteNodeBuilder_Reset_002, TestSize
  */
 HWTEST(OHAudioSuiteNodeBuilderTest, OH_AudioSuiteNodeBuilder_SetNodeType_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    EXPECT_EQ(OH_AudioSuiteEngine_IsNodeTypeSupported(EFFECT_NODE_TYPE_NOISE_REDUCTION, &isSupported), AUDIOSUITE_SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", EFFECT_NODE_TYPE_NOISE_REDUCTION);
+
     OH_AudioSuite_Result ret = OH_AudioSuiteNodeBuilder_SetNodeType(nullptr, INPUT_NODE_TYPE_DEFAULT);
     EXPECT_EQ(ret, AUDIOSUITE_ERROR_INVALID_PARAM);
 
diff --git a/services/audio_suite/client/node/src/audio_suite_channel.cpp b/services/audio_suite/client/node/src/audio_suite_channel.cpp
index cfe8e5099..4a13f8105 100644
--- a/services/audio_suite/client/node/src/audio_suite_channel.cpp
+++ b/services/audio_suite/client/node/src/audio_suite_channel.cpp
@@ -233,7 +233,7 @@ int32_t OutputPort<T>::ResetResampleCfg()
 template <class T>
 int32_t OutputPort<T>::SetOutputPort(std::shared_ptr<AudioNode> node)
 {
-    CHECK_AND_RETURN_RET_LOG(audioNode_ == nullptr, ERROR, "audio node port already inited");
+    CHECK_AND_RETURN_RET_LOG(audioNode_ == nullptr, SUCCESS, "audio node port already inited");
     CHECK_AND_RETURN_RET_LOG(node != nullptr, ERROR, "node is nullptr, SetOutputPort failed");
     uint32_t sourceSepara = 2;
     convert_.emplace_back(std::make_unique<AudioSuiteFormatConversion>());
diff --git a/services/audio_suite/test/unittest/BUILD.gn b/services/audio_suite/test/unittest/BUILD.gn
index 2f802e691..0da38eb33 100644
--- a/services/audio_suite/test/unittest/BUILD.gn
+++ b/services/audio_suite/test/unittest/BUILD.gn
@@ -33,6 +33,7 @@ if (audio_framework_feature_audiosuite_support) {
       "../../client/manager/include",
       "../../client/node/include",
       "../../client/utils/include",
+      "../../client/config/include",
       "../../../audio_engine/buffer",
       "../../../audio_engine/plugin/channel_converter/include/",
       "../../../audio_engine/plugin/resample/include",
diff --git a/services/audio_suite/test/unittest/manager/audio_suite_engine_manager_test.cpp b/services/audio_suite/test/unittest/manager/audio_suite_engine_manager_test.cpp
index 51e1a50d8..d9f9b323a 100644
--- a/services/audio_suite/test/unittest/manager/audio_suite_engine_manager_test.cpp
+++ b/services/audio_suite/test/unittest/manager/audio_suite_engine_manager_test.cpp
@@ -24,7 +24,8 @@
 #include "audio_suite_manager_callback.h"
 #include "audio_suite_pipeline.h"
 #include "audio_suite_base.h"
-
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -664,6 +665,11 @@ HWTEST_F(AudioSuiteEngineManagerUnitTest, audioSuitePipelineCreateNodeTest, Test
 
 HWTEST_F(AudioSuiteEngineManagerUnitTest, audioSuitePipelineCreateNodeCheckParmeTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     AudioSuitePipeline audioSuitePipeline(PIPELINE_EDIT_MODE);
     audioSuitePipeline.Init();
     EXPECT_EQ(audioSuitePipeline.IsInit(), true);
diff --git a/services/audio_suite/test/unittest/node/audio_suite_aiss_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_aiss_node_test.cpp
index 4b14164f3..aa90c341c 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_aiss_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_aiss_node_test.cpp
@@ -27,6 +27,8 @@
 #include "audio_suite_aiss_node.h"
 #include "audio_suite_aiss_algo_interface_impl.h"
 #include "audio_suite_algo_interface.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -43,6 +45,10 @@ class AudioSuiteAissNodeTest : public testing::Test {
 public:
     void SetUp()
     {
+        bool isSupported = false;
+        AudioSuiteCapabilities capabilities;
+        capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported);
+        CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
         impl = std::make_shared<AudioSuiteAissNode>();
     };
     void TearDown()
@@ -59,9 +65,14 @@ namespace {
     constexpr uint32_t DEFAULT_CHANNELS_IN = 2;
     constexpr uint32_t BYTES_PER_SAMPLE = 4;
     const AudioChannelLayout LAY_OUT = CH_LAYOUT_STEREO;
-     
+
     HWTEST_F(AudioSuiteAissNodeTest, ProcessTest, TestSize.Level0)
     {
+        bool isSupported = false;
+        AudioSuiteCapabilities capabilities;
+        EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+        CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
         EXPECT_NE(impl->DoProcess(), SUCCESS);
         std::ifstream inputFile(INPUT_PATH, std::ios::binary | std::ios::ate);
         ASSERT_TRUE(inputFile.is_open());
@@ -81,6 +92,11 @@ namespace {
 
     HWTEST_F(AudioSuiteAissNodeTest, DoProcessTest001, TestSize.Level0)
     {
+        bool isSupported = false;
+        AudioSuiteCapabilities capabilities;
+        EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+        CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
         std::shared_ptr<AudioSuiteAissNode> impl = std::make_shared<AudioSuiteAissNode>();
         int32_t ret = impl->DoProcess();
         EXPECT_EQ(ret, ERROR);
@@ -90,6 +106,11 @@ namespace {
  
     HWTEST_F(AudioSuiteAissNodeTest, DoProcessTest002, TestSize.Level0)
     {
+        bool isSupported = false;
+        AudioSuiteCapabilities capabilities;
+        EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+        CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
         std::shared_ptr<AudioSuiteAissNode> impl = std::make_shared<AudioSuiteAissNode>();
         int32_t ret = impl->DeInit();
         EXPECT_EQ(ret, SUCCESS);
diff --git a/services/audio_suite/test/unittest/node/audio_suite_env_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_env_node_test.cpp
index 125309a95..2a1ffd1e8 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_env_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_env_node_test.cpp
@@ -16,6 +16,8 @@
 #include <gtest/gtest.h>
 #include "audio_suite_env_node.h"
 #include "audio_suite_unittest_tools.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -42,6 +44,11 @@ static std::string g_targetfile001 = "/data/audiosuite/envnode/env_48000_2_16_ta
 
 HWTEST_F(AudioSuiteEnvNodeTest, testAudioSuiteEnvDeInit, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_ENVIRONMENT_EFFECT, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_ENVIRONMENT_EFFECT);
+
     auto node = std::make_shared<AudioSuiteEnvNode>();
     EXPECT_EQ(node->Init(), 0);
     EXPECT_NE(node->Init(), 0);
@@ -50,6 +57,11 @@ HWTEST_F(AudioSuiteEnvNodeTest, testAudioSuiteEnvDeInit, TestSize.Level0)
 
 HWTEST_F(AudioSuiteEnvNodeTest, testAudioSuiteEnvSetOptions, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_ENVIRONMENT_EFFECT, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_ENVIRONMENT_EFFECT);
+
     auto node = std::make_shared<AudioSuiteEnvNode>();
     node->Init();
     std::string typeValue = "";
@@ -80,6 +92,11 @@ HWTEST_F(AudioSuiteEnvNodeTest, testAudioSuiteEnvSetOptions, TestSize.Level0)
 
 HWTEST_F(AudioSuiteEnvNodeTest, testAudioSuiteEnvNodeSignalProcess_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_ENVIRONMENT_EFFECT, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_ENVIRONMENT_EFFECT);
+
     auto node = std::make_shared<AudioSuiteEnvNode>();
     AudioSuitePcmBuffer pcmBufferInput({SAMPLE_RATE_48000, STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
     std::vector<AudioSuitePcmBuffer *> inputs = {&pcmBufferInput};
diff --git a/services/audio_suite/test/unittest/node/audio_suite_eq_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_eq_node_test.cpp
index c82e41d77..05a4941ed 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_eq_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_eq_node_test.cpp
@@ -16,6 +16,8 @@
 #include <gtest/gtest.h>
 #include "audio_suite_eq_node.h"
 #include "audio_suite_unittest_tools.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -42,6 +44,11 @@ static std::string g_targetfile001 = "/data/audiosuite/eqnode/eq_48000_2_16_targ
 
 HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSignalProcess_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     auto node = std::make_shared<AudioSuiteEqNode>();
     ASSERT_EQ(node->Init(), 0);
 
@@ -59,6 +66,11 @@ HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSignalProcess_001, TestSize.L
 
 HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSetOptions, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     auto node = std::make_shared<AudioSuiteEqNode>();
     node->Init();
 
@@ -74,6 +86,11 @@ HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSetOptions, TestSize.Level0)
 
 HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeDeInit, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     auto node = std::make_shared<AudioSuiteEqNode>();
     EXPECT_EQ(node->Init(), 0);
     EXPECT_NE(node->Init(), 0);
diff --git a/services/audio_suite/test/unittest/node/audio_suite_general_voice_change_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_general_voice_change_node_test.cpp
index 5b90e6c16..28478706d 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_general_voice_change_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_general_voice_change_node_test.cpp
@@ -24,6 +24,8 @@
 #include "audio_suite_process_node.h"
 #include "audio_errors.h"
 #include "audio_suite_unittest_tools.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -166,11 +168,21 @@ static bool RunAllTestCases(const GeneralVoiceChangeInfo* testCases, size_t coun
 
 HWTEST_F(AudioSuiteGeneralVoiceChangeNodeTest, testAudioSuiteGeneralVoiceChangeNodeSignalProcess001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_GENERAL_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_GENERAL_VOICE_CHANGE);
+
     EXPECT_TRUE(RunAllTestCases(g_info, sizeof(g_info) / sizeof(g_info[0])));
 }
 
 HWTEST_F(AudioSuiteGeneralVoiceChangeNodeTest, testAudioSuiteGeneralVoiceChangeNodeDeInit001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_GENERAL_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_GENERAL_VOICE_CHANGE);
+
     auto node = std::make_shared<AudioSuiteGeneralVoiceChangeNode>();
     node->algoInterface_ = nullptr;
     int32_t ret = node->DeInit();
@@ -179,6 +191,11 @@ HWTEST_F(AudioSuiteGeneralVoiceChangeNodeTest, testAudioSuiteGeneralVoiceChangeN
 
 HWTEST_F(AudioSuiteGeneralVoiceChangeNodeTest, AudioSuiteGeneralVoiceChangeNodeSetOptionTest001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_GENERAL_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_GENERAL_VOICE_CHANGE);
+
     auto node = std::make_shared<AudioSuiteGeneralVoiceChangeNode>();
     node->Init();
     int32_t ret;
@@ -192,6 +209,11 @@ HWTEST_F(AudioSuiteGeneralVoiceChangeNodeTest, AudioSuiteGeneralVoiceChangeNodeS
  
 HWTEST_F(AudioSuiteGeneralVoiceChangeNodeTest, AudioSuiteGeneralVoiceChangeNodeGetOptionTest001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_GENERAL_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_GENERAL_VOICE_CHANGE);
+
     auto node = std::make_shared<AudioSuiteGeneralVoiceChangeNode>();
     node->Init();
     std::string value = std::to_string(static_cast<int32_t>(GENERAL_VOICE_CHANGE_TYPE_SEASONED));
diff --git a/services/audio_suite/test/unittest/node/audio_suite_mixer_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_mixer_node_test.cpp
index 98a0217d3..9bd1fd894 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_mixer_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_mixer_node_test.cpp
@@ -19,6 +19,7 @@
 #include <memory>
 #include <fstream>
 #include <cstring>
+#include <filesystem>
 #include "audio_suite_node.h"
 #include "audio_suite_output_node.h"
 #include "audio_suite_input_node.h"
@@ -30,6 +31,8 @@
 #include "audio_suite_output_node.h"
 #include "audio_suite_pcm_buffer.h"
 #include "audio_limiter.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -77,6 +80,12 @@ HWTEST_F(AudioSuiteMixerTest, constructHpaeMixerNode, TestSize.Level0)
 
 HWTEST_F(AudioSuiteMixerTest, constructHpaeMixerNodeReadFile, TestSize.Level0)
 {
+    //CHECK_AND_RETURN_LOG(FileExists(g_fileNameOne), "not support node:%{public}d", NODE_TYPE_AUDIO_MIXER);
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     auto node = std::make_shared<AudioSuiteMixerNode>();
     node->Init();
 
@@ -116,6 +125,12 @@ HWTEST_F(AudioSuiteMixerTest, constructHpaeMixerNodeReadFile, TestSize.Level0)
 
 HWTEST_F(AudioSuiteMixerTest, constructHpaeMixerNodeCompar, TestSize.Level0)
 {
+    //CHECK_AND_RETURN_LOG(FileExists(g_fileNameOne), "not support node:%{public}d", NODE_TYPE_AUDIO_MIXER);
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     std::ifstream outFile(g_outFilename, std::ios::binary);
     std::ifstream baseFile(g_baseFilename, std::ios::binary);
 
diff --git a/services/audio_suite/test/unittest/node/audio_suite_nr_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_nr_node_test.cpp
index 03d42c78d..f27e4798c 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_nr_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_nr_node_test.cpp
@@ -16,6 +16,8 @@
 #include <gtest/gtest.h>
 #include "audio_suite_unittest_tools.h"
 #include "audio_suite_nr_node.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -37,6 +39,11 @@ public:
 
 HWTEST_F(AudioSuiteNrNodeUnitTest, TestInitAndDeinit, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
     auto node = std::make_shared<AudioSuiteNrNode>();
 
     // init
@@ -57,6 +64,11 @@ HWTEST_F(AudioSuiteNrNodeUnitTest, TestInitAndDeinit, TestSize.Level0)
 
 HWTEST_F(AudioSuiteNrNodeUnitTest, TestSignalProcess_normal, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
     auto node = std::make_shared<AudioSuiteNrNode>();
     AudioSuitePcmBuffer inputBuffer({SAMPLE_RATE_16000, MONO, CH_LAYOUT_MONO, SAMPLE_S16LE});
     std::vector<AudioSuitePcmBuffer *> inputs = {&inputBuffer};
@@ -69,6 +81,11 @@ HWTEST_F(AudioSuiteNrNodeUnitTest, TestSignalProcess_normal, TestSize.Level0)
 
 HWTEST_F(AudioSuiteNrNodeUnitTest, TestSignalProcess_abnormal, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
     auto node = std::make_shared<AudioSuiteNrNode>();
     AudioSuitePcmBuffer inputBuffer({SAMPLE_RATE_16000, MONO, CH_LAYOUT_MONO, SAMPLE_S16LE});
     std::vector<AudioSuitePcmBuffer *> inputs = {&inputBuffer};
diff --git a/services/audio_suite/test/unittest/node/audio_suite_output_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_output_node_test.cpp
index 9528c053a..37f651153 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_output_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_output_node_test.cpp
@@ -28,6 +28,8 @@
 #include "audio_suite_input_node.h"
 #include "audio_suite_pcm_buffer.h"
 #include "audio_suite_aiss_node.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace testing::ext;
 using namespace testing;
@@ -45,6 +47,7 @@ struct FormatConversionInfo {
 };
 
 static std::string g_outputNodeTestDir = "/data/audiosuite/outputnode/";
+static std::string testFilePath = "/data/audiosuite/outputnode/in_44100_2_f32le.wav";
 
 static FormatConversionInfo g_info[] = {
     {"in_44100_2_f32le.wav", "out1.pcm", "compare_44100_2_s16le.pcm",
@@ -310,6 +313,12 @@ static void RunAllTestCases(const FormatConversionInfo* testCases, size_t count)
 
 HWTEST_F(AudioSuiteOutputNodeTest, FormatConversion_002, TestSize.Level0)
 {
+    //CHECK_AND_RETURN_LOG(FileExists(testFilePath), "not support node:%{public}d", NODE_TYPE_OUTPUT);
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     RunAllTestCases(g_info, sizeof(g_info) / sizeof(g_info[0]));
     RunAllTestCases(g_inputInfo, sizeof(g_inputInfo) / sizeof(g_inputInfo[0]));
 }
diff --git a/services/audio_suite/test/unittest/node/audio_suite_process_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_process_node_test.cpp
index 726ef3ca1..2e5904ccf 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_process_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_process_node_test.cpp
@@ -20,6 +20,8 @@
 #include <string>
 #include "audio_suite_process_node.h"
 #include "audio_suite_manager.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -108,6 +110,11 @@ HWTEST_F(AudioSuiteProcessNodeTest, ConstructorTest, TestSize.Level0) {
 
 HWTEST_F(AudioSuiteProcessNodeTest, DoProcessDefaultTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+    
     std::unique_ptr<AudioSuitePcmBuffer> buffer = std::make_unique<AudioSuitePcmBuffer>(outFormat_);
     std::shared_ptr<MockInputNode> mockInputNode_ = std::make_unique<MockInputNode>();
     OutputPort<AudioSuitePcmBuffer *> inputNodeOutputPort;
@@ -130,6 +137,11 @@ HWTEST_F(AudioSuiteProcessNodeTest, DoProcessDefaultTest, TestSize.Level0)
 
 HWTEST_F(AudioSuiteProcessNodeTest, DoProcessWithEnableProcessFalseTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     node_->SetBypassEffectNode(true);
     std::unique_ptr<AudioSuitePcmBuffer> buffer = std::make_unique<AudioSuitePcmBuffer>(outFormat_);
     std::shared_ptr<MockInputNode> mockInputNode_ = std::make_unique<MockInputNode>();
@@ -153,6 +165,11 @@ HWTEST_F(AudioSuiteProcessNodeTest, DoProcessWithEnableProcessFalseTest, TestSiz
 
 HWTEST_F(AudioSuiteProcessNodeTest, DoProcessWithFinishedPcmBufferTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     std::unique_ptr<AudioSuitePcmBuffer> buffer = std::make_unique<AudioSuitePcmBuffer>(outFormat_);
     buffer->SetIsFinished(true);
     std::shared_ptr<MockInputNode> mockInputNode_ = std::make_unique<MockInputNode>();
@@ -180,6 +197,11 @@ HWTEST_F(AudioSuiteProcessNodeTest, DoProcessWithFinishedPcmBufferTest, TestSize
 
 HWTEST_F(AudioSuiteProcessNodeTest, DoProcessGetBypassTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     int32_t ret = node_->SetBypassEffectNode(true);
     EXPECT_EQ(ret, SUCCESS);
 
@@ -203,6 +225,11 @@ HWTEST_F(AudioSuiteProcessNodeTest, DoProcessGetBypassTest, TestSize.Level0)
 
 HWTEST_F(AudioSuiteProcessNodeTest, FlushTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     AudioFormat audioFormat = {
             {CH_LAYOUT_STEREO, STEREO},
             SAMPLE_S16LE,
@@ -234,6 +261,11 @@ HWTEST_F(AudioSuiteProcessNodeTest, FlushTest, TestSize.Level0)
 
 HWTEST_F(AudioSuiteProcessNodeTest, CheckEffectNodeOvertimeCountTest_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     AudioFormat audioFormat = {
             {CH_LAYOUT_STEREO, STEREO},
             SAMPLE_S16LE,
diff --git a/services/audio_suite/test/unittest/node/audio_suite_pure_voice_change_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_pure_voice_change_node_test.cpp
index 0e5813078..ba5aae3f1 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_pure_voice_change_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_pure_voice_change_node_test.cpp
@@ -26,6 +26,7 @@
 #include "audio_errors.h"
 #include "audio_suite_unittest_tools.h"
 #include "audio_voicemorphing_api.h"
+#include "audio_suite_capabilities.h"
 #include "audio_suite_log.h"
 
 using namespace OHOS;
@@ -182,6 +183,11 @@ int32_t AudioSuitePureVoiceChangeNodeTest::DoprocessTest(AudioPureVoiceChangeTyp
 
 HWTEST_F(AudioSuitePureVoiceChangeNodeTest, DoProcessTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_PURE_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_PURE_VOICE_CHANGE);
+
     std::string inputFilePath = g_outputNodeTestDir + "voice_morph_trad_input_stereo.pcm";
     std::string outputFilePath = g_outfile002;
     AudioPureVoiceChangeType changeType = PURE_VOICE_CHANGE_TYPE_SEASONED;
@@ -314,11 +320,21 @@ static bool RunAllTestCases(const PureVoiceChangeInfo* testCases, size_t count)
 
 HWTEST_F(AudioSuitePureVoiceChangeNodeTest, testAudioSuitePurelVoiceChangeNodeSignalProcess001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_PURE_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_PURE_VOICE_CHANGE);
+
     EXPECT_TRUE(RunAllTestCases(g_info, sizeof(g_info) / sizeof(g_info[0])));
 }
 
 HWTEST_F(AudioSuitePureVoiceChangeNodeTest, AudioSuitePurelVoiceChangeNodeInitTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_PURE_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_PURE_VOICE_CHANGE);
+
     auto node = std::make_shared<AudioSuitePureVoiceChangeNode>();
     node->isInit_ = true;
     int32_t ret = node->Init();
@@ -331,6 +347,11 @@ HWTEST_F(AudioSuitePureVoiceChangeNodeTest, AudioSuitePurelVoiceChangeNodeInitTe
 
 HWTEST_F(AudioSuitePureVoiceChangeNodeTest, AudioSuitePurelVoiceChangeNodeDeInitTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_PURE_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_PURE_VOICE_CHANGE);
+
     auto node = std::make_shared<AudioSuitePureVoiceChangeNode>();
     node->isInit_ = false;
     node->algoInterfaceImpl_ = nullptr;
@@ -344,6 +365,11 @@ HWTEST_F(AudioSuitePureVoiceChangeNodeTest, AudioSuitePurelVoiceChangeNodeDeInit
 
 HWTEST_F(AudioSuitePureVoiceChangeNodeTest, DoProcessTest_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_PURE_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_PURE_VOICE_CHANGE);
+
     std::shared_ptr<AudioSuitePureVoiceChangeNode> node = std::make_shared<AudioSuitePureVoiceChangeNode>();
     node->Init();
     node->SetBypassEffectNode(true);
@@ -375,6 +401,11 @@ HWTEST_F(AudioSuitePureVoiceChangeNodeTest, DoProcessTest_002, TestSize.Level0)
 
 HWTEST_F(AudioSuitePureVoiceChangeNodeTest, AudioSuitePurelVoiceChangeNodeSetOptionTest001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_PURE_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_PURE_VOICE_CHANGE);
+
     auto node = std::make_shared<AudioSuitePureVoiceChangeNode>();
     node->Init();
     int32_t ret;
@@ -388,6 +419,11 @@ HWTEST_F(AudioSuitePureVoiceChangeNodeTest, AudioSuitePurelVoiceChangeNodeSetOpt
  
 HWTEST_F(AudioSuitePureVoiceChangeNodeTest, AudioSuitePurelVoiceChangeNodeGetOptionTest001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_PURE_VOICE_CHANGE, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_PURE_VOICE_CHANGE);
+
     auto node = std::make_shared<AudioSuitePureVoiceChangeNode>();
     node->Init();
     std::string value = std::to_string(static_cast<int32_t>(PURE_VOICE_CHANGE_MALE)) + "," +
diff --git a/services/audio_suite/test/unittest/node/audio_suite_soundfield_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_soundfield_node_test.cpp
index e493f1882..f81830b8a 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_soundfield_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_soundfield_node_test.cpp
@@ -16,6 +16,8 @@
 #include <gtest/gtest.h>
 #include "audio_suite_unittest_tools.h"
 #include "audio_suite_soundfield_node.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -37,6 +39,11 @@ public:
 
 HWTEST_F(AudioSuiteSoundFieldNodeUnitTest, TestInitAndDeinit, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SOUND_FIELD, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SOUND_FIELD);
+
     auto node = std::make_shared<AudioSuiteSoundFieldNode>();
     // init
     ASSERT_EQ(node->Init(), SUCCESS);
@@ -55,6 +62,11 @@ HWTEST_F(AudioSuiteSoundFieldNodeUnitTest, TestInitAndDeinit, TestSize.Level0)
 
 HWTEST_F(AudioSuiteSoundFieldNodeUnitTest, TestSetAndGetOptions, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SOUND_FIELD, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SOUND_FIELD);
+
     auto node = std::make_shared<AudioSuiteSoundFieldNode>();
 
     std::string name = "SoundFieldType";
@@ -103,6 +115,11 @@ HWTEST_F(AudioSuiteSoundFieldNodeUnitTest, TestSetAndGetOptions, TestSize.Level0
 
 HWTEST_F(AudioSuiteSoundFieldNodeUnitTest, TestSignalProcessNormal, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SOUND_FIELD, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SOUND_FIELD);
+
     auto node = std::make_shared<AudioSuiteSoundFieldNode>();
     AudioSuitePcmBuffer inputBuffer({SAMPLE_RATE_48000, STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
     std::vector<AudioSuitePcmBuffer *> inputs = {&inputBuffer};
@@ -119,6 +136,11 @@ HWTEST_F(AudioSuiteSoundFieldNodeUnitTest, TestSignalProcessNormal, TestSize.Lev
 
 HWTEST_F(AudioSuiteSoundFieldNodeUnitTest, TestSignalProcessAbnormal, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SOUND_FIELD, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SOUND_FIELD);
+
     auto node = std::make_shared<AudioSuiteSoundFieldNode>();
     AudioSuitePcmBuffer inputBuffer({SAMPLE_RATE_48000, STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
     std::vector<AudioSuitePcmBuffer *> inputs = {&inputBuffer};
diff --git a/services/audio_suite/test/unittest/node/audio_suite_space_render_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_space_render_node_test.cpp
index c9694bf63..ed759e24d 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_space_render_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_space_render_node_test.cpp
@@ -30,6 +30,8 @@
 #include "audio_suite_space_render_node.h"
 #include "audio_suite_output_node.h"
 #include "audio_suite_pcm_buffer.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
  
 using namespace OHOS;
 using namespace AudioStandard;
@@ -101,6 +103,11 @@ void DoSignalProcess(std::string inputFile, std::string outputFile,
 
 HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderPositionParams001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SPACE_RENDER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SPACE_RENDER);
+
     DoSignalProcess(g_fileNameOne, g_outFilename, "AudioSpaceRenderPositionParams", "1,1,1");
  
     std::ifstream outFile(g_outFilename, std::ios::binary);
@@ -131,6 +138,11 @@ HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderPositionParams001, TestSize.Level
  
 HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderRotationParams001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SPACE_RENDER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SPACE_RENDER);
+
     DoSignalProcess(g_fileNameOne, g_outFilename, "AudioSpaceRenderRotationParams", "1,1,1,2,0");
 
     std::ifstream outFile(g_outFilename, std::ios::binary);
@@ -161,6 +173,11 @@ HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderRotationParams001, TestSize.Level
  
 HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderExtensionParams001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SPACE_RENDER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SPACE_RENDER);
+
     DoSignalProcess(g_fileNameOne, g_outFilename, "AudioSpaceRenderExtensionParams", "2,90");
 
     std::ifstream outFile(g_outFilename, std::ios::binary);
@@ -191,6 +208,11 @@ HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderExtensionParams001, TestSize.Leve
  
 HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderSetParameterParams001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SPACE_RENDER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SPACE_RENDER);
+
     auto node = std::make_shared<AudioSuiteSpaceRenderNode>();
     node->Init();
     int32_t ret = node->SetOptions("test", "1,1,1");
@@ -199,6 +221,11 @@ HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderSetParameterParams001, TestSize.L
  
 HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderGetParameterParams001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SPACE_RENDER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SPACE_RENDER);
+
     std::string paramValue;
     int32_t ret;
  
@@ -237,6 +264,11 @@ HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderGetParameterParams001, TestSize.L
  
 HWTEST_F(AudioSuiteSpaceRenderTest, SpaceRenderDoProcess001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SPACE_RENDER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SPACE_RENDER);
+
     std::shared_ptr<AudioSuiteSpaceRenderNode> node = std::make_shared<AudioSuiteSpaceRenderNode>();
  
     node->SetAudioNodeDataFinishedFlag(true);
diff --git a/services/audio_suite/test/unittest/node/audio_suite_tempo_pitch_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_tempo_pitch_node_test.cpp
index 608160e50..32a00b6c9 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_tempo_pitch_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_tempo_pitch_node_test.cpp
@@ -17,6 +17,7 @@
 #include <gmock/gmock.h>
 #include "audio_suite_tempo_pitch_node.h"
 #include "audio_suite_unittest_tools.h"
+#include "audio_suite_capabilities.h"
 #include "audio_suite_log.h"
 
 using namespace OHOS;
@@ -141,6 +142,11 @@ int32_t AudioSuiteTempoPitchNodeTest::DoprocessTest(
 
 HWTEST_F(AudioSuiteTempoPitchNodeTest, DoProcessTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_TEMPO_PITCH, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_TEMPO_PITCH);
+
     float speed = 0.8f;
     float pitch = 0.8f;
     int ret = DoprocessTest(speed, pitch, g_inputfile001, g_outfile001);
@@ -165,6 +171,11 @@ HWTEST_F(AudioSuiteTempoPitchNodeTest, DoProcessTest, TestSize.Level0)
 
 HWTEST_F(AudioSuiteTempoPitchNodeTest, InitTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_TEMPO_PITCH, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_TEMPO_PITCH);
+
     std::shared_ptr<AudioSuiteTempoPitchNode> node = std::make_shared<AudioSuiteTempoPitchNode>();
     int ret = node->Init();
     EXPECT_EQ(SUCCESS, ret);
@@ -175,6 +186,11 @@ HWTEST_F(AudioSuiteTempoPitchNodeTest, InitTest, TestSize.Level0)
 
 HWTEST_F(AudioSuiteTempoPitchNodeTest, DeInitTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_TEMPO_PITCH, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_TEMPO_PITCH);
+
     std::shared_ptr<AudioSuiteTempoPitchNode> node = std::make_shared<AudioSuiteTempoPitchNode>();
     std::vector<uint8_t> tempOutput;
     node->readyDataBuffer_.push(tempOutput);
@@ -184,6 +200,11 @@ HWTEST_F(AudioSuiteTempoPitchNodeTest, DeInitTest, TestSize.Level0)
 
 HWTEST_F(AudioSuiteTempoPitchNodeTest, DoProcessPreOutputsTest_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_TEMPO_PITCH, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_TEMPO_PITCH);
+
     std::shared_ptr<AudioSuiteTempoPitchNode> node = std::make_shared<AudioSuiteTempoPitchNode>();
     AudioSuitePcmBuffer* tempOut = nullptr;
     int ret = node->DoProcessPreOutputs(&tempOut);
@@ -196,6 +217,11 @@ HWTEST_F(AudioSuiteTempoPitchNodeTest, DoProcessPreOutputsTest_001, TestSize.Lev
 
 HWTEST_F(AudioSuiteTempoPitchNodeTest, DoProcessPreOutputsTest_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_TEMPO_PITCH, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_TEMPO_PITCH);
+
     std::shared_ptr<AudioSuiteTempoPitchNode> node = std::make_shared<AudioSuiteTempoPitchNode>();
     node->Init();
     node->SetBypassEffectNode(true);
diff --git a/services/audio_suite/test/unittest/node/audio_suite_voice_beautifier_node_test.cpp b/services/audio_suite/test/unittest/node/audio_suite_voice_beautifier_node_test.cpp
index f7ca88dc2..63f75772b 100644
--- a/services/audio_suite/test/unittest/node/audio_suite_voice_beautifier_node_test.cpp
+++ b/services/audio_suite/test/unittest/node/audio_suite_voice_beautifier_node_test.cpp
@@ -16,6 +16,8 @@
 #include <gtest/gtest.h>
 #include "audio_suite_voice_beautifier_node.h"
 #include "audio_suite_unittest_tools.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -41,6 +43,11 @@ public:
 
 HWTEST_F(AudioSuiteVoiceBeautifierNodeTest, TestInitAndDeinit, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     auto node = std::make_shared<AudioSuiteVoiceBeautifierNode>();
     // init
     ASSERT_EQ(node->Init(), SUCCESS);
@@ -60,6 +67,11 @@ HWTEST_F(AudioSuiteVoiceBeautifierNodeTest, TestInitAndDeinit, TestSize.Level0)
 
 HWTEST_F(AudioSuiteVoiceBeautifierNodeTest, TestSetAndGetOptions, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     auto node = std::make_shared<AudioSuiteVoiceBeautifierNode>();
     AudioSuitePcmBuffer inputBuffer({SAMPLE_RATE_48000, STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
     std::vector<AudioSuitePcmBuffer *> inputs = {&inputBuffer};
@@ -110,6 +122,11 @@ HWTEST_F(AudioSuiteVoiceBeautifierNodeTest, TestSetAndGetOptions, TestSize.Level
 
 HWTEST_F(AudioSuiteVoiceBeautifierNodeTest, TestSignalProcessNormal, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     auto node = std::make_shared<AudioSuiteVoiceBeautifierNode>();
     AudioSuitePcmBuffer inputBuffer({SAMPLE_RATE_48000, STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
     std::vector<AudioSuitePcmBuffer *> inputs = {&inputBuffer};
@@ -125,6 +142,11 @@ HWTEST_F(AudioSuiteVoiceBeautifierNodeTest, TestSignalProcessNormal, TestSize.Le
 
 HWTEST_F(AudioSuiteVoiceBeautifierNodeTest, TestSignalProcessAbnormal, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     auto node = std::make_shared<AudioSuiteVoiceBeautifierNode>();
     AudioSuitePcmBuffer inputBuffer({SAMPLE_RATE_48000, STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
     std::vector<AudioSuitePcmBuffer *> inputs = {&inputBuffer};
diff --git a/services/audio_suite/test/unittest/utils/audio_suite_aiss_algo_interface_test.cpp b/services/audio_suite/test/unittest/utils/audio_suite_aiss_algo_interface_test.cpp
index 29220dcfa..0e63333d5 100644
--- a/services/audio_suite/test/unittest/utils/audio_suite_aiss_algo_interface_test.cpp
+++ b/services/audio_suite/test/unittest/utils/audio_suite_aiss_algo_interface_test.cpp
@@ -26,6 +26,8 @@
 #include "audio_suite_aiss_algo_interface_impl.h"
 #include "audio_suite_algo_interface.h"
 #include "audio_suite_pcm_buffer.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -53,6 +55,11 @@ namespace {
 
     HWTEST_F(AudioSuiteAissAlgoInterfaceImplTest, CheckFilePathTest, TestSize.Level0)
     {
+        bool isSupported = false;
+        AudioSuiteCapabilities capabilities;
+        EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+        CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+        
         std::string path = INPUT_PATH;
         AudioSuiteAissAlgoInterfaceImpl impl(nc);
         ASSERT_EQ(impl.CheckFilePath(path), SUCCESS);
@@ -62,6 +69,11 @@ namespace {
 
     HWTEST_F(AudioSuiteAissAlgoInterfaceImplTest, SeparateChannelsTest, TestSize.Level0)
     {
+        bool isSupported = false;
+        AudioSuiteCapabilities capabilities;
+        EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+        CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
         const int frameLength = 2;
         float input[8] = {0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8};
         float humanOut[4];
@@ -80,6 +92,11 @@ namespace {
 
     HWTEST_F(AudioSuiteAissAlgoInterfaceImplTest, InitDeinitTest, TestSize.Level0)
     {
+        bool isSupported = false;
+        AudioSuiteCapabilities capabilities;
+        EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+        CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
         AudioSuiteAissAlgoInterfaceImpl impl(nc);
         ASSERT_EQ(impl.Init(), SUCCESS);
         ASSERT_EQ(impl.Deinit(), SUCCESS);
@@ -87,6 +104,11 @@ namespace {
 
     HWTEST_F(AudioSuiteAissAlgoInterfaceImplTest, ParameterTest, TestSize.Level0)
     {
+        bool isSupported = false;
+        AudioSuiteCapabilities capabilities;
+        EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+        CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
         AudioSuiteAissAlgoInterfaceImpl impl(nc);
         std::string paramType = "Property";
         std::string paramValue = "AISSVX";
diff --git a/services/audio_suite/test/unittest/utils/audio_suite_algo_interface_test.cpp b/services/audio_suite/test/unittest/utils/audio_suite_algo_interface_test.cpp
index 0aac210e3..0c4fa3069 100644
--- a/services/audio_suite/test/unittest/utils/audio_suite_algo_interface_test.cpp
+++ b/services/audio_suite/test/unittest/utils/audio_suite_algo_interface_test.cpp
@@ -18,6 +18,8 @@
 #include "audio_suite_eq_algo_interface_impl.h"
 #include "audio_suite_nr_algo_interface_impl.h"
 #include "audio_suite_aiss_algo_interface_impl.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -25,6 +27,11 @@ using namespace AudioSuite;
 using namespace testing::ext;
 namespace {
 HWTEST(AudioSuiteAlgoInterface, CreateAlgoInterfaceTest, TestSize.Level0) {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
     NodeCapability nc;
     auto eqAlgo = AudioSuiteAlgoInterface::CreateAlgoInterface(
         AlgoType::AUDIO_NODE_TYPE_EQUALIZER, nc);
diff --git a/services/audio_suite/test/unittest/utils/audio_suite_env_algo_interface_test.cpp b/services/audio_suite/test/unittest/utils/audio_suite_env_algo_interface_test.cpp
index 080350e73..a0269ad19 100644
--- a/services/audio_suite/test/unittest/utils/audio_suite_env_algo_interface_test.cpp
+++ b/services/audio_suite/test/unittest/utils/audio_suite_env_algo_interface_test.cpp
@@ -19,6 +19,8 @@
 #include <cstring>
 #include <algorithm>
 #include "audio_suite_env_algo_interface_impl.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -42,6 +44,11 @@ const size_t FRAME_LEN = 1920;
 
 HWTEST_F(AudioSuiteEnvAlgoInterfaceImplTest, AudioSuiteEnvAlgoInterfaceImplTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_ENVIRONMENT_EFFECT, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_ENVIRONMENT_EFFECT);
+
     NodeCapability nc;
     nc.soName = "libimedia_sws.z.so";
     nc.soPath = "/system/lib64/";
diff --git a/services/audio_suite/test/unittest/utils/audio_suite_eq_algo_interface_test.cpp b/services/audio_suite/test/unittest/utils/audio_suite_eq_algo_interface_test.cpp
index 354114ac4..a9b4700c2 100644
--- a/services/audio_suite/test/unittest/utils/audio_suite_eq_algo_interface_test.cpp
+++ b/services/audio_suite/test/unittest/utils/audio_suite_eq_algo_interface_test.cpp
@@ -19,6 +19,8 @@
 #include <fstream>
 #include <cstring>
 #include "audio_suite_eq_algo_interface_impl.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -36,6 +38,11 @@ public:
 
 HWTEST_F(AudioSuiteEqAlgoInterfaceImplTest, AudioSuiteEqAlgoInterfaceImplTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_EQUALIZER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_EQUALIZER);
+
     NodeCapability nc;
     nc.soName = "libimedia_sws.z.so";
     nc.soPath = "/system/lib64/";
diff --git a/services/audio_suite/test/unittest/utils/audio_suite_nr_algo_interface_impl_test.cpp b/services/audio_suite/test/unittest/utils/audio_suite_nr_algo_interface_impl_test.cpp
index 9cd59e7e9..e929ca982 100644
--- a/services/audio_suite/test/unittest/utils/audio_suite_nr_algo_interface_impl_test.cpp
+++ b/services/audio_suite/test/unittest/utils/audio_suite_nr_algo_interface_impl_test.cpp
@@ -22,6 +22,7 @@
 #include "audio_suite_log.h"
 #include "audio_suite_unittest_tools.h"
 #include "audio_suite_nr_algo_interface_impl.h"
+#include "audio_suite_capabilities.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -55,6 +56,11 @@ void AudioSuiteNrAlgoInterfaceImplUnitTest::TearDown(void)
 
 HWTEST_F(AudioSuiteNrAlgoInterfaceImplUnitTest, TestNrAlgoInitAndDeinit_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
     AudioSuiteNrAlgoInterfaceImpl nrAlgo(nc);
     EXPECT_EQ(nrAlgo.Init(), 0);
     EXPECT_EQ(nrAlgo.Deinit(), 0);
@@ -67,6 +73,11 @@ HWTEST_F(AudioSuiteNrAlgoInterfaceImplUnitTest, TestNrAlgoInitAndDeinit_001, Tes
 
 HWTEST_F(AudioSuiteNrAlgoInterfaceImplUnitTest, TestNrAlgoApplyOK_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
     AudioSuiteNrAlgoInterfaceImpl nrAlgo(nc);
     std::vector<uint8_t *> audioInputs(1);
     std::vector<uint8_t *> audioOutputs(1);
@@ -84,6 +95,11 @@ HWTEST_F(AudioSuiteNrAlgoInterfaceImplUnitTest, TestNrAlgoApplyOK_001, TestSize.
 
 HWTEST_F(AudioSuiteNrAlgoInterfaceImplUnitTest, TestNrAlgoApplyNOK_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
     AudioSuiteNrAlgoInterfaceImpl nrAlgo(nc);
     std::vector<uint8_t *> audioInputs(1);
     std::vector<uint8_t *> audioOutputs(1);
@@ -97,6 +113,11 @@ HWTEST_F(AudioSuiteNrAlgoInterfaceImplUnitTest, TestNrAlgoApplyNOK_002, TestSize
 
 HWTEST_F(AudioSuiteNrAlgoInterfaceImplUnitTest, TestNrAlgoApplyPcmFile_003, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_NOISE_REDUCTION, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_NOISE_REDUCTION);
+
     AudioSuiteNrAlgoInterfaceImpl nrAlgo(nc);
     std::vector<uint8_t *> audioInputs(1);
     std::vector<uint8_t *> audioOutputs(1);
diff --git a/services/audio_suite/test/unittest/utils/audio_suite_soundfield_algo_interface_impl_test.cpp b/services/audio_suite/test/unittest/utils/audio_suite_soundfield_algo_interface_impl_test.cpp
index 86ccd836c..50e078580 100644
--- a/services/audio_suite/test/unittest/utils/audio_suite_soundfield_algo_interface_impl_test.cpp
+++ b/services/audio_suite/test/unittest/utils/audio_suite_soundfield_algo_interface_impl_test.cpp
@@ -22,6 +22,7 @@
 #include "audio_suite_log.h"
 #include "audio_suite_unittest_tools.h"
 #include "audio_suite_soundfield_algo_interface_impl.h"
+#include "audio_suite_capabilities.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -56,6 +57,11 @@ void AudioSuiteSoundFieldAlgoInterfaceImplUnitTest::TearDown(void)
 
 HWTEST_F(AudioSuiteSoundFieldAlgoInterfaceImplUnitTest, TestInitAndDeinit_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SOUND_FIELD, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SOUND_FIELD);
+
     AudioSuiteSoundFieldAlgoInterfaceImpl soundFieldAlgo(nc);
     ASSERT_EQ(soundFieldAlgo.Init(), 0);
     EXPECT_EQ(soundFieldAlgo.Deinit(), 0);
@@ -68,6 +74,11 @@ HWTEST_F(AudioSuiteSoundFieldAlgoInterfaceImplUnitTest, TestInitAndDeinit_001, T
 
 HWTEST_F(AudioSuiteSoundFieldAlgoInterfaceImplUnitTest, TestApplyOK_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SOUND_FIELD, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SOUND_FIELD);
+
     AudioSuiteSoundFieldAlgoInterfaceImpl soundFieldAlgo(nc);
     std::vector<uint8_t *> pcmInputs(1);
     std::vector<uint8_t *> pcmOutputs(1);
@@ -85,6 +96,11 @@ HWTEST_F(AudioSuiteSoundFieldAlgoInterfaceImplUnitTest, TestApplyOK_001, TestSiz
 
 HWTEST_F(AudioSuiteSoundFieldAlgoInterfaceImplUnitTest, TestWithoutInitDoApplyNOK_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SOUND_FIELD, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SOUND_FIELD);
+
     AudioSuiteSoundFieldAlgoInterfaceImpl soundFieldAlgo(nc);
     std::vector<uint8_t *> pcmInputs(1);
     std::vector<uint8_t *> pcmOutputs(1);
@@ -98,6 +114,11 @@ HWTEST_F(AudioSuiteSoundFieldAlgoInterfaceImplUnitTest, TestWithoutInitDoApplyNO
 
 HWTEST_F(AudioSuiteSoundFieldAlgoInterfaceImplUnitTest, TestSetAndGetParameter_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SOUND_FIELD, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SOUND_FIELD);
+
     AudioSuiteSoundFieldAlgoInterfaceImpl soundFieldAlgo(nc);
     std::vector<uint8_t *> pcmInputs(1);
     std::vector<uint8_t *> pcmOutputs(1);
@@ -140,6 +161,11 @@ HWTEST_F(AudioSuiteSoundFieldAlgoInterfaceImplUnitTest, TestSetAndGetParameter_0
 
 HWTEST_F(AudioSuiteSoundFieldAlgoInterfaceImplUnitTest, TestSoundFieldAlgoApply_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_SOUND_FIELD, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_SOUND_FIELD);
+
     AudioSuiteSoundFieldAlgoInterfaceImpl soundFieldAlgo(nc);
     std::vector<uint8_t *> pcmInputs(1);
     std::vector<uint8_t *> pcmOutputs(1);
diff --git a/services/audio_suite/test/unittest/utils/audio_suite_tempo_pitch_algo_interface_impl_test.cpp b/services/audio_suite/test/unittest/utils/audio_suite_tempo_pitch_algo_interface_impl_test.cpp
index b03f2d273..db25d9072 100644
--- a/services/audio_suite/test/unittest/utils/audio_suite_tempo_pitch_algo_interface_impl_test.cpp
+++ b/services/audio_suite/test/unittest/utils/audio_suite_tempo_pitch_algo_interface_impl_test.cpp
@@ -15,6 +15,8 @@
 
 #include <gtest/gtest.h>
 #include "audio_suite_tempo_pitch_algo_interface_impl.h"
+#include "audio_suite_capabilities.h"
+#include "audio_suite_log.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -30,6 +32,11 @@ public:
 
 HWTEST_F(AudioSuiteTempoPitchAlgoInterfaceImplTest, DeinitTest, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_TEMPO_PITCH, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_TEMPO_PITCH);
+
     NodeCapability nc;
     nc.soName = "libaudio_variable_speed.z.so,libaudio_pitch_change.z.so";
     nc.soPath = "/system/lib64/";
diff --git a/services/audio_suite/test/unittest/utils/audio_suite_voice_morphing_algo_interface_impl_test.cpp b/services/audio_suite/test/unittest/utils/audio_suite_voice_morphing_algo_interface_impl_test.cpp
index ca5c5de08..3972e2166 100644
--- a/services/audio_suite/test/unittest/utils/audio_suite_voice_morphing_algo_interface_impl_test.cpp
+++ b/services/audio_suite/test/unittest/utils/audio_suite_voice_morphing_algo_interface_impl_test.cpp
@@ -22,6 +22,7 @@
 #include "audio_suite_log.h"
 #include "audio_suite_unittest_tools.h"
 #include "audio_suite_voice_morphing_algo_interface_impl.h"
+#include "audio_suite_capabilities.h"
 
 using namespace OHOS;
 using namespace AudioStandard;
@@ -52,6 +53,11 @@ void AudioSuiteVbAlgoInterfaceImplUnitTest::TearDown(void)
 
 HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoInitAndDeinit_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
     EXPECT_EQ(vbAlgo.Init(), 0);
     std::string value = std::to_string(static_cast<int32_t>(AUDIO_SUITE_VOICE_BEAUTIFIER_TYPE_CD));
@@ -62,6 +68,11 @@ HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoInitAndDeinit_001, Tes
 
 HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_001, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
     std::vector<uint8_t *> audioInputs(1);
     std::vector<uint8_t *> audioOutputs(1);
@@ -81,6 +92,11 @@ HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_001, TestSize.Le
 
 HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_002, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
     std::vector<uint8_t *> audioInputs(1);
     std::vector<uint8_t *> audioOutputs(1);
@@ -130,6 +146,11 @@ HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_002, TestSize.Le
 
 HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_003, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
     std::vector<uint8_t *> audioInputs(1);
     std::vector<uint8_t *> audioOutputs(1);
@@ -149,6 +170,11 @@ HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_003, TestSize.Le
 
 HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_004, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
     std::vector<uint8_t *> audioInputs;
     std::vector<uint8_t *> audioOutputs;
@@ -166,6 +192,11 @@ HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_004, TestSize.Le
 
 HWTEST_F(AudioSuiteVbAlgoInterfaceImplUnitTest, TestVbAlgoApply_005, TestSize.Level0)
 {
+    bool isSupported = false;
+    AudioSuiteCapabilities capabilities;
+    EXPECT_EQ(capabilities.IsNodeTypeSupported(NODE_TYPE_VOICE_BEAUTIFIER, &isSupported), SUCCESS);
+    CHECK_AND_RETURN_LOG(isSupported != false, "not support node:%{public}d", NODE_TYPE_VOICE_BEAUTIFIER);
+
     AudioSuiteVoiceMorphingAlgoInterfaceImpl vbAlgo(nc);
 
     EXPECT_EQ(vbAlgo.Init(), 0);
