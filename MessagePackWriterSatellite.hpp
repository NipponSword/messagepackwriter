/**
 * @file
 * @brief MessagePackWriter satellite
 *
 * @copyright Copyright (c) 2025 DESY and the Constellation authors.
 * This software is distributed under the terms of the EUPL-1.2 License, copied verbatim in the file "LICENSE.md".
 * SPDX-License-Identifier: EUPL-1.2
 */

#pragma once

#include <filesystem>
#include <fstream>
#include <string_view>
#include <vector>

#include <msgpack/pack_decl.hpp>
#include <msgpack/sbuffer_decl.hpp>

#include "constellation/core/config/Configuration.hpp"
#include "constellation/core/config/value_types.hpp"
#include "constellation/core/message/CDTP2Message.hpp"
#include "constellation/core/protocol/CSCP_definitions.hpp"
#include "constellation/satellite/ReceiverSatellite.hpp"

class MessagePackWriterSatellite final : public constellation::satellite::ReceiverSatellite {
public:
    MessagePackWriterSatellite(std::string_view type, std::string_view name, std::string_view version);

    void initializing(constellation::config::Configuration& config) final;
    void reconfiguring(const constellation::config::Configuration& partial_config) final;
    void starting(std::string_view run_identifier) final;
    void stopping() final;
    void failure(constellation::protocol::CSCP::State previous_state, std::string_view reason) final;

protected:
    void receive_bor(std::string_view sender,
                     const constellation::config::Dictionary& user_tags,
                     const constellation::config::Dictionary& config) final;
    void receive_data(std::string_view sender, const constellation::message::CDTP2Message::DataRecord& datat_record) final;
    void receive_eor(std::string_view sender,
                     const constellation::config::Dictionary& user_tags,
                     const constellation::config::Dictionary& run_metadata) final;

private:
    void write();

private:
    std::filesystem::path base_path_;
    std::string file_name_pattern_;
    std::ofstream file_;
    msgpack::sbuffer sbuf_;
    msgpack::packer<msgpack::sbuffer> packer_;
    std::vector<char> buffer_;
};
