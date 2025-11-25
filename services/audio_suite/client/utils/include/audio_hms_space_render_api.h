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
 
#ifndef AUDIO_HMS_SPACE_RENDER_API_H
#define AUDIO_HMS_SPACE_RENDER_API_H
 
#ifdef __cplusplus
extern "C" {
#endif
 
#define SPACE_RENDER_OK (0)
#define SPACE_RENDER_UNKNOWN (-1)
#define SPACE_RENDER_INV_MODE_PARAM (-2)
#define SPACE_RENDER_INV_CART_POINT_PARAM (-3)
#define SPACE_RENDER_INV_ROTATION_TIME_PARAM (-4)
#define SPACE_RENDER_INV_ROTATION_DIRECTION_PARAM (-5)
#define SPACE_RENDER_INV_EXPAND_ANGLE_PARAM (-6)
#define SPACE_RENDER_INV_EXPAND_RADIUS_PARAM (-7)
#define SPACE_RENDER_INV_HANDLE (-11)         // 句柄错误
#define SPACE_RENDER_INV_PARAM (-12)          // 参数句柄错误
#define SPACE_RENDER_ERR_STATUS (-13)         // 算法未初始化
#define SPACE_RENDER_MEM_FAIL (-14)           // 内存操作失败
#define SPACE_RENDER_MODEL_LOAD_FAIL (-15)    // 模型加载失败
 
static const float SPACE_RENDER_MIN_CART_POINT_DISTANCE = -5.0f;
static const float SPACE_RENDER_MAX_CART_POINT_DISTANCE = 5.0f;
static const float SPACE_RENDER_MIN_ROTATION_TIME = 2.0f;
static const float SPACE_RENDER_MAX_ROTATION_TIME = 40.0f;
static const int SPACE_RENDER_MIN_EXPAND_ANGLE = 1;
static const int SPACE_RENDER_MAX_EXPAND_ANGLE = 360;
static const float SPACE_RENDER_MIN_EXPAND_RADIUS = 1.0f;
static const float SPACE_RENDER_MAX_EXPAND_RADIUS = 5.0f;
 
// 算法规格结构体
typedef struct {
    bool currentDeviceSupport;       // 当前设备是否支持算法
    bool realTimeSupport;            // 算法是否支持实时
    unsigned int frameLenSpecs;      // 帧长规格
    unsigned int sampleRateSpecs;    // 采样率支持
    unsigned int channelCountSpecs;  // 声道数支持
    unsigned int sampleFormatSpecs;  // 位深规格支持，1:16bit 0:24bit 2:32bit
} SpaceRenderSpeces;
 
// 算法模式枚举
typedef enum {
    SPACE_RENDER_MODE_STATIC = 1,    // 固定摆位
    SPACE_RENDER_MODE_ROTATION = 2,  // 旋转
    SPACE_RENDER_MODE_EXPAND = 3,    // 拓展
} SpaceRenderMode;
 
// 旋转模式枚举
typedef enum {
    SPACE_RENDER_ROTATION_MODE_CCW = 0,   // 逆时针
    SPACE_RENDER_ROTATION_MODE_CW = 1,  // 顺时针
} SpaceRenderRotationMode;
 
// 算法参数结构体
typedef struct {
    SpaceRenderMode mode;                       // 模式 固定摆位、旋转、拓展
    float cartPoint[3];                         // 空间坐标(x, y, z)，直角坐标系
    float rotationTime;                         // 旋转一周时间，单位：秒
    SpaceRenderRotationMode rotationDirection;  // 顺时针、逆时针
    float expandRadius;                         // 扩展半径
    int expandAngle;                            // 拓展角度
} SpaceRenderParam;
 
// =============================================================================
// 函数名称: SpaceRenderGetSpeces
// 功能描述：获取算法规格
// 返回参数: SpaceRenderSpeces -- 算法规格结构体
// =============================================================================
SpaceRenderSpeces SpaceRenderGetSpeces(void);
 
// =============================================================================
// 函数名称: SpaceRenderGetSize
// 功能描述：获取算法所需内存大小
// 输入参数：params -- 算法参数指针
// 返回参数: 内存大小，> 0表示成功，其他返回值表示失败
// =============================================================================
int SpaceRenderGetSize(const SpaceRenderParam *params);
 
// =============================================================================
// 函数名称: SpaceRenderGetLateSamples
// 功能描述：获取算法延迟样点
// 输入参数：params -- 算法参数指针
// 返回参数: 算法延迟样点，>= 0表示成功，其他返回值表示失败
// =============================================================================
int SpaceRenderGetLateSamples(const char *phandle);
 
// =============================================================================
// 函数名称: SpaceRenderInit
// 功能描述：初始化算法内存
// 输入参数：params        -- 算法参数结构体指针
// 输出参数：pHandle       -- 句柄指针
// 返回参数: ret返回码，0表示成功，其他返回码表示失败
// =============================================================================
int SpaceRenderInit(char *phandle, const SpaceRenderParam *params);
 
// =============================================================================
// 函数名称: SpaceRenderApply
// 功能描述：执行算法处理
// 输入参数：pHandle    -- 句柄
//     pcmIn           -- 输入pcm内存指针
//     int inSampleCnt -- 输入样点数
// 输出参数: pcmOut -- 输出pcm内存指针
// 返回参数: ret返回码，0表示成功，其他返回码表示失败
// =============================================================================
int SpaceRenderApply(char *phandle, const short *pcmIn, const int inSampleCnt, short *pcmOut);
 
// =============================================================================
// 函数名称: SpaceRenderRelease
// 功能描述：清空句柄并释放算法内存
// 输入参数：pHandle       -- 句柄
// 返回参数: ret返回码，0表示成功，其他返回码表示失败
// =============================================================================
int SpaceRenderRelease(char *phandle);
 
#ifdef __cplusplus
}
#endif
 
#endif