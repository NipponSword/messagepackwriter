/**
 * @file
 * @brief Implementation of the MessagePackWriter satellite
 *
 * @copyright Copyright (c) 2025 DESY and the Constellation authors.
 * This software is distributed under the terms of the EUPL-1.2 License, copied verbatim in the file "LICENSE.md".
 * SPDX-License-Identifier: EUPL-1.2
 */

#include "MessagePackWriterSatellite.hpp"

#include <cstddef>
#include <format>
#include <ios>
#include <string>
#include <string_view>
#include <utility>

#include <msgpack.hpp>

#include "constellation/core/config/Configuration.hpp"
#include "constellation/core/config/value_types.hpp"
#include "constellation/core/log/log.hpp"
#include "constellation/core/message/CDTP2Message.hpp"
#include "constellation/core/protocol/CSCP_definitions.hpp"
#include "constellation/core/utils/std_future.hpp"
#include "constellation/satellite/exceptions.hpp"
#include "constellation/satellite/ReceiverSatellite.hpp"

using namespace constellation::config;
using namespace constellation::message;
using namespace constellation::protocol::CSCP;
using namespace constellation::satellite;
using namespace constellation::utils;

MessagePackWriterSatellite::MessagePackWriterSatellite(std::string_view type,
                                                       std::string_view name,
                                                       std::string_view version)
    : ReceiverSatellite(type, name, version), packer_(sbuf_) {
    support_reconfigure();
}

void MessagePackWriterSatellite::initializing(Configuration& config) {
    // Get output directory
    base_path_ = config.getPath("output_directory");
    validate_output_directory(base_path_);
    // Configure file name pattern
    try {
        file_name_pattern_ = config.get<std::string>("file_name_pattern", "data_{}.raw");
        // Attempt to format with a dummy run number to see that it is working
        const auto formatted = std::vformat(file_name_pattern_, std::make_format_args("dummy"));
        LOG(DEBUG) << "Successfully tested format, files will be named like " << formatted;
    } catch(const std::format_error&) {
        throw InvalidValueError(config,
                                "file_name_pattern",
                                "Formatting file name pattern with run identifier failed, one placeholder required");
    }
    // Resize file buffer
    const auto buffer_size = config.get<std::size_t>("buffer_size", 128) * 1024;
    buffer_.resize(buffer_size);
}

void MessagePackWriterSatellite::reconfiguring(const constellation::config::Configuration& partial_config) {
    // Reconfiguring of the output directory
    if(partial_config.has("output_directory")) {
        base_path_ = partial_config.getPath("output_directory");
        validate_output_directory(base_path_);
    }
}

void MessagePackWriterSatellite::starting(std::string_view run_identifier) {
    // Open target file
    file_ = create_output_file(base_path_, std::vformat(file_name_pattern_, std::make_format_args(run_identifier)));
    // Use custom file buffer
    file_.rdbuf()->pubsetbuf(buffer_.data(), static_cast<std::streamsize>(buffer_.size()));
}

void MessagePackWriterSatellite::stopping() {
    // Close the file
    if(file_.is_open()) {
        file_.close();
    }
}

void MessagePackWriterSatellite::failure(State /*previous_state*/, std::string_view /*reason*/) {
    // Try to close the file
    if(file_.is_open()) {
        file_.close();
    }
}

void MessagePackWriterSatellite::receive_bor(std::string_view sender,
                                             const Dictionary& user_tags,
                                             const Dictionary& config) {
    // Array with length 3: name, type, payload
    packer_.pack_array(3);
    packer_.pack(sender);
    packer_.pack(std::to_underlying(CDTP2Message::Type::BOR));
    // Payload: array with length 2: user tags and config
    packer_.pack_array(2);
    packer_.pack(user_tags);
    packer_.pack(config);

    write();
}

void MessagePackWriterSatellite::receive_data(std::string_view sender, const CDTP2Message::DataRecord& datat_record) {
    // Array with length 3: name, type, payload
    packer_.pack_array(3);
    packer_.pack(sender);
    packer_.pack(std::to_underlying(CDTP2Message::Type::DATA));
    // Payload: data record
    packer_.pack(datat_record);

    write();
}

void MessagePackWriterSatellite::receive_eor(std::string_view sender,
                                             const Dictionary& user_tags,
                                             const Dictionary& run_metadata) {
    // Array with length 3: name, type, payload
    packer_.pack_array(3);
    packer_.pack(sender);
    packer_.pack(std::to_underlying(CDTP2Message::Type::EOR));
    // Payload: array with length 2: user tags and run metadata
    packer_.pack_array(2);
    packer_.pack(user_tags);
    packer_.pack(run_metadata);

    write();
}

void MessagePackWriterSatellite::write() {
    // Note: this might result in a force flush, but the msgpack unpacker can handle this
    file_.write(sbuf_.data(), static_cast<std::streamsize>(sbuf_.size()));
    sbuf_.clear();

    if(!file_.good()) [[unlikely]] {
        throw SatelliteError("Error writing to file");
    }
}
