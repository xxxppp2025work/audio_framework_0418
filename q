[1mdiff --git a/frameworks/native/audiorenderer/src/audio_renderer.cpp b/frameworks/native/audiorenderer/src/audio_renderer.cpp[m
[1mindex 1e68902b14..38c9d035f6 100644[m
[1m--- a/frameworks/native/audiorenderer/src/audio_renderer.cpp[m
[1m+++ b/frameworks/native/audiorenderer/src/audio_renderer.cpp[m
[36m@@ -2265,9 +2265,6 @@[m [muint32_t AudioRendererPrivate::GetUnderflowCountInner() const[m
 void AudioRendererPrivate::InitSwitchInfo(IAudioStream::StreamClass targetClass, IAudioStream::SwitchInfo &info)[m
 {[m
     audioStream_->GetSwitchInfo(info);[m
[31m-    if (targetClass == IAudioStream::VOIP_STREAM) {[m
[31m-        info.rendererInfo.originalFlag = AUDIO_FLAG_VOIP_FAST;[m
[31m-    }[m
 [m
     if (rendererInfo_.rendererFlags == AUDIO_FLAG_VOIP_DIRECT) {[m
         info.rendererInfo.originalFlag = AUDIO_FLAG_VOIP_DIRECT;[m
[36m@@ -2364,6 +2361,9 @@[m [mbool AudioRendererPrivate::GenerateNewStream(IAudioStream::StreamClass targetCla[m
 [m
     // create new IAudioStream[m
     targetClass = DecideStreamClassAndUpdateRendererInfo(flag);[m
[32m+[m[32m    if (targetClass == IAudioStream::VOIP_STREAM) {[m
[32m+[m[32m        info.rendererInfo.originalFlag = AUDIO_FLAG_VOIP_FAST;[m
[32m+[m[32m    }[m
     std::shared_ptr<IAudioStream> newAudioStream = IAudioStream::GetPlaybackStream(targetClass, switchInfo.params,[m
         switchInfo.eStreamType, appInfo_.appUid);[m
     CHECK_AND_RETURN_RET_LOG(newAudioStream != nullptr, false, "SetParams GetPlayBackStream failed.");[m
