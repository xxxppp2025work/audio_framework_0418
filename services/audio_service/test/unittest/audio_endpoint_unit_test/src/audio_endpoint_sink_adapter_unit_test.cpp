/*
 * Copyright (c) 2024-2025 Huawei Device Co., Ltd.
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

#include "audio_endpoint_sink_adapter_unit_test.h"

#include "audio_endpoint_sink_adapter.h"
#include "audio_utils.h"
#include "audio_service_log.h"


using namespace testing;
using namespace OHOS::AudioStandard;

namespace OHOS {
namespace AudioStandard {

/*
 * @tc.name: SinkAdapterOperationChecker_IsOtherEndpointRunning_001
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_IsOtherEndpointRunning_001
 * @tc.desc: Test IsOtherEndpointRunning with empty operation map
 */
HWTEST_F(SinkAdapterOperationCheckerTest, IsOtherEndpointRunning_001, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType key = "test_endpoint";

    bool result = checker_->IsOtherEndpointRunning(fastRenderId, key);
    EXPECT_FALSE(result);
}

/*
 * @tc.name: SinkAdapterOperationChecker_IsOtherEndpointRunning_002
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_IsOtherEndpointRunning_002
 * @tc.desc: Test IsOtherEndpointRunning with same key but different status
 */
HWTEST_F(SinkAdapterOperationCheckerTest, IsOtherEndpointRunning_002, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType key1 = "endpoint1";
    KeyType key2 = "endpoint2";

    // Add operations
    checker_->AddOperation(fastRenderId, key1, AudioEndpoint::EndpointStatus::RUNNING);
    checker_->AddOperation(fastRenderId, key2, AudioEndpoint::EndpointStatus::IDLE);

    // Check if other endpoint is running (should return false since endpoint2 is IDLE)
    bool result = checker_->IsOtherEndpointRunning(fastRenderId, key1);
    EXPECT_FALSE(result);
}

/*
 * @tc.name: SinkAdapterOperationChecker_IsOtherEndpointRunning_003
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_IsOtherEndpointRunning_003
 * @tc.desc: Test IsOtherEndpointRunning with other endpoint running
 */
HWTEST_F(SinkAdapterOperationCheckerTest, IsOtherEndpointRunning_003, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType key1 = "endpoint1";
    KeyType key2 = "endpoint2";

    // Add operations - both running
    checker_->AddOperation(fastRenderId, key1, AudioEndpoint::EndpointStatus::RUNNING);
    checker_->AddOperation(fastRenderId, key2, AudioEndpoint::EndpointStatus::RUNNING);

    // Check if other endpoint is running (should return true)
    bool result1 = checker_->IsOtherEndpointRunning(fastRenderId, key1);
    bool result2 = checker_->IsOtherEndpointRunning(fastRenderId, key2);

    EXPECT_TRUE(result1);
    EXPECT_TRUE(result2);
}

/*
 * @tc.name: SinkAdapterOperationChecker_IsOtherEndpointRunning_004
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_IsOtherEndpointRunning_004
 * @tc.desc: Test IsOtherEndpointRunning with different fastRenderId
 */
HWTEST_F(SinkAdapterOperationCheckerTest, IsOtherEndpointRunning_004, TestSize.Level1)
{
    FastRenderIdType fastRenderId1 = 123;
    FastRenderIdType fastRenderId2 = 456;
    KeyType key = "test_endpoint";

    // Add operation to different fastRenderId
    checker_->AddOperation(fastRenderId1, key, AudioEndpoint::EndpointStatus::RUNNING);

    // Check with different fastRenderId (should return false)
    bool result = checker_->IsOtherEndpointRunning(fastRenderId2, key);
    EXPECT_FALSE(result);
}

/*
 * @tc.name: SinkAdapterOperationChecker_IsOtherEndpointRunning_005
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_IsOtherEndpointRunning_005
 * @tc.desc: Test IsOtherEndpointRunning with multiple endpoints mixed status
 */
HWTEST_F(SinkAdapterOperationCheckerTest, IsOtherEndpointRunning_005, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType keys[] = {"endpoint1", "endpoint2", "endpoint3", "endpoint4"};
    AudioEndpoint::EndpointStatus statuses[] = {
        AudioEndpoint::EndpointStatus::RUNNING,
        AudioEndpoint::EndpointStatus::IDLE,
        AudioEndpoint::EndpointStatus::RUNNING,
        AudioEndpoint::EndpointStatus::IDLE
    };

    // Add multiple operations
    for (size_t i = 0; i < sizeof(keys)/sizeof(keys[0]); ++i) {
        checker_->AddOperation(fastRenderId, keys[i], statuses[i]);
    }

    // Test each endpoint
    EXPECT_TRUE(checker_->IsOtherEndpointRunning(fastRenderId, keys[0])); // endpoint1 should find endpoint3 running
    EXPECT_TRUE(checker_->IsOtherEndpointRunning(fastRenderId, keys[2])); // endpoint3 should find endpoint1 running
    EXPECT_FALSE(checker_->IsOtherEndpointRunning(fastRenderId, keys[1])); // endpoint2 is IDLE, others are IDLE or same
    EXPECT_FALSE(checker_->IsOtherEndpointRunning(fastRenderId, keys[3])); // endpoint4 is IDLE, others are IDLE or same
}

/*
 * @tc.name: SinkAdapterOperationChecker_AddOperation_001
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_AddOperation_001
 * @tc.desc: Test AddOperation with single operation
 */
HWTEST_F(SinkAdapterOperationCheckerTest, AddOperation_001, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType key = "test_endpoint";
    AudioEndpoint::EndpointStatus status = AudioEndpoint::EndpointStatus::RUNNING;

    checker_->AddOperation(fastRenderId, key, status);

    // Verify the operation was added by checking if other endpoints are running
    bool result = checker_->IsOtherEndpointRunning(fastRenderId, key);
    EXPECT_FALSE(result); // Should be false since it's the only operation
}

/*
 * @tc.name: SinkAdapterOperationChecker_AddOperation_002
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_AddOperation_002
 * @tc.desc: Test AddOperation with multiple operations same fastRenderId
 */
HWTEST_F(SinkAdapterOperationCheckerTest, AddOperation_002, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType key1 = "endpoint1";
    KeyType key2 = "endpoint2";

    checker_->AddOperation(fastRenderId, key1, AudioEndpoint::EndpointStatus::RUNNING);
    checker_->AddOperation(fastRenderId, key2, AudioEndpoint::EndpointStatus::RUNNING);

    // Both should detect the other is running
    EXPECT_TRUE(checker_->IsOtherEndpointRunning(fastRenderId, key1));
    EXPECT_TRUE(checker_->IsOtherEndpointRunning(fastRenderId, key2));
}

/*
 * @tc.name: SinkAdapterOperationChecker_AddOperation_003
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_AddOperation_003
 * @tc.desc: Test AddOperation with different fastRenderIds
 */
HWTEST_F(SinkAdapterOperationCheckerTest, AddOperation_003, TestSize.Level1)
{
    FastRenderIdType fastRenderId1 = 123;
    FastRenderIdType fastRenderId2 = 456;
    KeyType key = "test_endpoint";

    checker_->AddOperation(fastRenderId1, key, AudioEndpoint::EndpointStatus::RUNNING);
    checker_->AddOperation(fastRenderId2, key, AudioEndpoint::EndpointStatus::RUNNING);

    // Operations in different fastRenderIds should not interfere
    EXPECT_FALSE(checker_->IsOtherEndpointRunning(fastRenderId1, key));
    EXPECT_FALSE(checker_->IsOtherEndpointRunning(fastRenderId2, key));
}

/*
 * @tc.name: SinkAdapterOperationChecker_UpdateStatus_001
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_UpdateStatus_001
 * @tc.desc: Test UpdateStatus with existing operation
 */
HWTEST_F(SinkAdapterOperationCheckerTest, UpdateStatus_001, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType key = "test_endpoint";

    // Add operation as RUNNING
    checker_->AddOperation(fastRenderId, key, AudioEndpoint::EndpointStatus::RUNNING);

    // Update to IDLE
    checker_->UpdateStatus(fastRenderId, key, AudioEndpoint::EndpointStatus::IDLE);

    // Verify status was updated
    bool result = checker_->IsOtherEndpointRunning(fastRenderId, key);
    EXPECT_FALSE(result); // Should be false since status is now IDLE
}

/*
 * @tc.name: SinkAdapterOperationChecker_UpdateStatus_002
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_UpdateStatus_002
 * @tc.desc: Test UpdateStatus with non-existing operation
 */
HWTEST_F(SinkAdapterOperationCheckerTest, UpdateStatus_002, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType key = "non_existing_endpoint";

    // Try to update non-existing operation (should not crash)
    checker_->UpdateStatus(fastRenderId, key, AudioEndpoint::EndpointStatus::RUNNING);

    // Verify no operation was added
    bool result = checker_->IsOtherEndpointRunning(fastRenderId, key);
    EXPECT_FALSE(result);
}

/*
 * @tc.name: SinkAdapterOperationChecker_UpdateStatus_003
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_UpdateStatus_003
 * @tc.desc: Test UpdateStatus with multiple operations
 */
HWTEST_F(SinkAdapterOperationCheckerTest, UpdateStatus_003, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType key1 = "endpoint1";
    KeyType key2 = "endpoint2";

    // Add both operations as RUNNING
    checker_->AddOperation(fastRenderId, key1, AudioEndpoint::EndpointStatus::RUNNING);
    checker_->AddOperation(fastRenderId, key2, AudioEndpoint::EndpointStatus::RUNNING);

    // Update one to IDLE
    checker_->UpdateStatus(fastRenderId, key1, AudioEndpoint::EndpointStatus::IDLE);

    // Verify updates
    EXPECT_FALSE(checker_->IsOtherEndpointRunning(fastRenderId, key1)); // endpoint1 is now IDLE
    EXPECT_FALSE(checker_->IsOtherEndpointRunning(fastRenderId, key2)); // endpoint2 should not find other RUNNING
}

/*
 * @tc.name: SinkAdapterOperationChecker_UpdateStatus_004
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_UpdateStatus_004
 * @tc.desc: Test UpdateStatus with same status
 */
HWTEST_F(SinkAdapterOperationCheckerTest, UpdateStatus_004, TestSize.Level1)
{
    FastRenderIdType fastRenderId = 123;
    KeyType key = "test_endpoint";

    checker_->AddOperation(fastRenderId, key, AudioEndpoint::EndpointStatus::RUNNING);

    // Update to same status
    checker_->UpdateStatus(fastRenderId, key, AudioEndpoint::EndpointStatus::RUNNING);

    // Should remain unchanged
    bool result = checker_->IsOtherEndpointRunning(fastRenderId, key);
    EXPECT_FALSE(result); // Still the only operation
}

/*
 * @tc.name: SinkAdapterOperationChecker_ThreadSafety_001
 * @tc.type: FUNC
 * @tc.number: SinkAdapterOperationChecker_ThreadSafety_001
 * @tc.desc: Test thread safety with concurrent operations
 */
HWTEST_F(SinkAdapterOperationCheckerTest, ThreadSafety_001, TestSize.Level1)
{
    constexpr int THREAD_COUNT = 4;
    constexpr int OPERATIONS_PER_THREAD = 100;
    FastRenderIdType fastRenderId = 123;

    std::vector<std::thread> threads;

    for (int i = 0; i < THREAD_COUNT; ++i) {
        threads.emplace_back([this, fastRenderId, i]() {
            for (int j = 0; j < OPERATIONS_PER_THREAD; ++j) {
                std::string key = "endpoint_" + std::to_string(i) + "_" + std::to_string(j);
                checker_->AddOperation(fastRenderId, key, AudioEndpoint::EndpointStatus::RUNNING);
                checker_->UpdateStatus(fastRenderId, key, AudioEndpoint::EndpointStatus::IDLE);
                checker_->IsOtherEndpointRunning(fastRenderId, key);
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    // Test should complete without crashes or deadlocks
    SUCCEED();
}

} // namespace AudioStandard
} // namespace OHOS