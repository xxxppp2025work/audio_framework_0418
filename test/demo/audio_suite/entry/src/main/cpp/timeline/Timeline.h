/*
 * Copyright (c) 2025 Huawei Device Co., Ltd. 2025-2025. ALL rights reserved.
 */

#ifndef AUDIOEDITTESTAPP_TIMELINE_H
#define AUDIOEDITTESTAPP_TIMELINE_H
#include <map>
#include <string>
#include <vector>

struct AudioAsset {
    long startTime = 0;
    long endTime = 0;
    long pcmBufferLength = 0;
    int sampleRate = 0;
    int channels = 0;
    int bitsPerSample = 0;
    std::vector<std::string> effectNodeIdList = {};
    long currentPcmBufferIndex = 0;
};

struct AudioTrack {
    std::string trackId;
    bool isSilent = false;
    std::multimap<long, AudioAsset> assets;
    long maxEndTime = 0;
    long currentTime = 0;
};

class Timeline {
public:
    ~Timeline() = default;
    static Timeline& getInstance();
    void clear();
    // AudioTrack
    bool addAudioTrack(AudioTrack& track);
    bool deleteAudioTrack(const std::string& trackId);
    bool deleteAllAudioTrack();
    bool updateAudioTrack(AudioTrack& track);
    AudioTrack* getAudioTrack(const std::string& trackId);
    bool setAudioTrack(const std::string& trackId, AudioTrack& track);
    bool setAudioTrackSilent(const std::vector<std::string>& trackIds, const std::vector<bool>& isSilents);
    // AudioAsset
    bool addAudioAsset(const std::string &trackId, AudioAsset &asset, long oldStartTime, std::vector<long> &indexs,
                       bool isCopyMultiple);
    bool updateAudioAsset(const std::string& trackId, AudioAsset& asset, long startIndex, long endIndex);
    bool deleteAudioAsset(const std::string& trackId, const long startTime);
    AudioAsset* getAudioAsset(const std::string& trackId, const long startTime);
    bool setAudioAsset(const std::string& trackId, const long startTime, AudioAsset& asset);
    bool setAudioAssetStartTime(const std::string& trackId, const long originStartTime, const long newStartTime);
    bool setAudioAssetPcmBufferLength(const std::string& trackId, const long startTime, const long pcmBufferLength);
    std::vector<std::string> getAudioAssetEffectNodeIdList(const std::string& trackId, const long startTime);
    bool addAudioAssetEffectNode(const std::string& trackId, const long startTime,
                                 const std::string& effectNodeId);
    bool deleteAudioAssetEffectNode(const std::string& trackId, const long startTime,
                                    const std::string& effectNodeId);
    // AudioAsset Operation
    bool copyAudioAsset(const std::string& trackId, const std::string& srcAssetId, const std::string& copyAssetId);
    bool splitAudioAsset(const std::string& trackId, const std::string& srcAssetId, long splitTime,
                         const std::string& splitLeftAssetId, const std::string& splitRightAssetId);
    // PcmBuffer Operation 
    bool getPcmBuffer(void* pcmBuffer, const std::string& trackId, const long startTime);
    
    void resetCurrent(const long currentTime);
private:
    Timeline() = default;
private:
    long currentTime = 0;
    std::map<std::string, AudioTrack> audioTrackMap;
};

#endif //AUDIOEDITTESTAPP_TIMELINE_H
