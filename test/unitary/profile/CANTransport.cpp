// Copyright 2026 Proyectos y Sistemas de Mantenimiento SL (eProsima).
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

/*
 * The first data byte of a CAN FD frame is the payload length, chosen by the peer.
 * The transport must never copy more than its buffer holds, nor more than the frame carries.
 *
 * The CAN socket is replaced by a socketpair, so no CAN interface is needed.
 */

extern "C"
{
#include <c/profile/transport/can/can_transport_posix.c>
}

#include <gtest/gtest.h>

#include <algorithm>
#include <array>

TEST(CANTransport, PayloadLongerThanBufferIsNotCopied)
{
    int fds[2];
    ASSERT_EQ(0, socketpair(AF_UNIX, SOCK_SEQPACKET, 0, fds));

    struct canfd_frame frame = {};
    frame.len = CANFD_MAX_DLEN;
    frame.data[0] = CANFD_MTU - 1;  // claims 71 payload bytes: more than the frame and the buffer hold
    ssize_t sent = write(fds[1], &frame, sizeof(frame));
    ASSERT_EQ(ssize_t(sizeof(frame)), sent);  // the whole frame went out

    uxrCANPlatform platform = {};
    platform.poll_fd.fd = fds[0];
    platform.poll_fd.events = POLLIN;

    std::array<uint8_t, UXR_CAN_TRANSPORT_MTU + 16> buffer;
    buffer.fill(0xAA);
    uint8_t errcode = 0;
    size_t received = uxr_read_can_data_platform(&platform, buffer.data(), UXR_CAN_TRANSPORT_MTU, 0, &errcode);

    EXPECT_EQ(0u, received);
    EXPECT_TRUE(std::all_of(buffer.begin() + UXR_CAN_TRANSPORT_MTU, buffer.end(), [](uint8_t byte)
            {
                return 0xAA == byte;
            }));

    close(fds[0]);
    close(fds[1]);
}
