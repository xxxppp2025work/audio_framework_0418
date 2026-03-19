# Audio Framework - Agent Guide

This guide helps agentic coding agents work effectively with the OpenHarmony audio framework.

## Build System

This project uses the GN (Generate Ninja) build system, not npm, cargo, or Makefile.

### Build Commands

```bash
# Build the entire audio framework
./build.sh --product-name <product> --build-target audio_framework

# Build specific component
./build.sh --product-name <product> --build-target //foundation/multimedia/audio_framework/services/audio_service:audio_service

# Clean build
./build.sh --product-name <product> --ccache --clean
```

### Test Commands

Tests are organized in `test/` directory with unit tests, fuzz tests, module tests, and benchmarks.

```bash
# Run all unit tests
./build.sh --product-name <product> --build-target //foundation/multimedia/audio_framework/test:audio_unit_test

# Run all fuzz tests
./build.sh --product-name <product> --build-target //foundation/multimedia/audio_framework/test:audio_fuzz_test

# Run module tests
./build.sh --product-name <product> --build-target //foundation/multimedia/audio_framework/test:audio_module_test

# Run benchmark tests
./build.sh --product-name <product> --build-target //foundation/multimedia/audio_framework/test:audio_benchmark_test

# Run a single unit test (example)
./build.sh --product-name <product> --build-target //foundation/multimedia/audio_framework/frameworks/native/audiorenderer/test/unittest/renderer_test:audio_renderer_unit_test
```

Test targets are defined in `test/BUILD.gn`. Common test patterns:
- Unit tests: `test/unittest/` directories
- Fuzz tests: `test/fuzztest/` directories  
- Module tests: `test/moduletest/` directories
- Benchmark tests: `test/benchmark/` directories

### Lint/Typecheck

This is a C++ GN project. Linting is handled during compilation. No separate lint/typecheck commands exist.

## Code Style Guidelines

### File Headers

All source files must include the Apache 2.0 license header:

```cpp
/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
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
```

### Namespaces

All code lives in `OHOS::AudioStandard` namespace:

```cpp
namespace OHOS {
namespace AudioStandard {

// Code here

}  // namespace AudioStandard
}  // namespace OHOS
```

### Naming Conventions

- **Classes**: PascalCase (e.g., `AudioSystemManager`, `AudioRenderer`)
- **Methods/Functions**: camelCase (e.g., `GetInstance()`, `SetVolume()`)
- **Constants/Enums**: UPPER_CASE (e.g., `SUCCESS`, `ERR_INVALID_PARAM`, `STREAM_MUSIC`)
- **Member variables**: camelCase with trailing underscore (e.g., `rendererStateChangeCallbacks_`)
- **File names**: snake_case (e.g., `audio_system_manager.cpp`, `audio_renderer.h`)

### Imports and Includes

Order includes systematically:
1. Corresponding header (for .cpp files)
2. System headers
3. Third-party headers
4. Project headers

```cpp
#include "audio_system_manager.h"

#include <mutex>
#include <memory>

#include "audio_errors.h"
#include "audio_common_log.h"
#include "audio_manager_util.h"
```

### Logging

Use the logging macros from `audio_common_log.h`:

```cpp
#ifndef LOG_TAG
#define LOG_TAG "AudioSystemManager"
#endif

#include "audio_common_log.h"

// Usage
AUDIO_DEBUG_LOG("Debug message");
AUDIO_INFO_LOG("Info message with param: %{public}d", value);
AUDIO_WARNING_LOG("Warning message");
AUDIO_ERROR_LOG("Error message");
```

### Error Handling

Use error codes from `audio_errors.h`:

```cpp
#include "audio_errors.h"

// Common error codes
SUCCESS = 0
ERR_INVALID_PARAM
ERR_ILLEGAL_STATE
ERR_OPERATION_FAILED
ERR_NOT_SUPPORTED
ERR_PERMISSION_DENIED
ERR_MEMORY_ALLOC_FAILED

// Return pattern
int32_t SomeFunction() {
    CHECK_AND_RETURN_RET_LOG(ptr != nullptr, ERR_INVALID_PARAM, "ptr is null");
    return SUCCESS;
}
```

### Smart Pointers and Memory Management

Prefer smart pointers over raw pointers:

```cpp
std::unique_ptr<AudioRenderer> audioRenderer;
std::shared_ptr<AudioRendererStateChangeCallback> callback;
```

### Thread Safety

Use mutexes for thread safety with RAII pattern:

```cpp
std::mutex mutex_;

void ThreadSafeMethod() {
    std::lock_guard<std::mutex> lock(mutex_);
    // Critical section
}
```

### Singletons

Use static local variable pattern for singletons:

```cpp
AudioSystemManager *AudioSystemManager::GetInstance()
{
    static AudioSystemManager audioManager;
    return &audioManager;
}
```

### Using Directives

Many files use `using namespace std;` at function scope, not file scope:

```cpp
void SomeFunction() {
    using namespace std;
    // Use vector, string, etc. without std:: prefix
}
```

### Constants

Use `constexpr` for compile-time constants:

```cpp
constexpr int MODULE_AUDIO = 1;
constexpr int SUBSYSTEM_AUDIO = 30;
```

### Build Files (BUILD.gn)

Build targets follow GN conventions. Test targets use `testonly = true`:

```gn
group("audio_unit_test") {
  testonly = true
  deps = [
    "//path/to/test1:target1",
    "//path/to/test2:target2",
  ]
}
```

## Project Structure

```
interfaces/inner_api/native/    # Internal API headers
interfaces/kits/               # External API headers
frameworks/native/             # Native framework implementation
frameworks/js/napi/            # JavaScript bindings
services/audio_service/         # Audio service implementation
services/audio_policy/          # Audio policy service
services/audio_engine/          # Audio engine
test/                          # All tests
  unittest/                     # Unit tests
  fuzztest/                    # Fuzz tests
  moduletest/                  # Module tests
  benchmark/                   # Benchmark tests
```

## Common Patterns

### Callback Registration

Callbacks are typically `std::shared_ptr` to interface classes:

```cpp
int32_t RegisterAudioRendererEventListener(
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET_LOG(callback != nullptr, ERR_INVALID_PARAM, "callback is null");
    // Implementation
}
```

### Parameter Validation

Always validate parameters before use:

```cpp
CHECK_AND_RETURN_RET_LOG(param != nullptr, ERR_INVALID_PARAM, "param is null");
CHECK_AND_RETURN_RET_LOG(value >= 0, ERR_INVALID_PARAM, "value must be non-negative");
```

### Return Values

Functions return `int32_t` error codes, not exceptions:

```cpp
int32_t SomeFunction() {
    if (errorCondition) {
        return ERR_INVALID_PARAM;
    }
    return SUCCESS;
}
```

## Key Dependencies

The audio framework depends on many OpenHarmony components including:
- `hilog` - Logging
- `hitrace` - Tracing
- `hisysevent` - System events
- `ipc` - Inter-process communication
- `safwk` - System ability framework
- `napi` - Node.js API for JavaScript bindings
- `pulseaudio` - Audio server
- `libuv` - Async I/O
