/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2025 SoftAtHome
**
** Redistribution and use in source and binary forms, with or without modification,
** are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
** this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
** this list of conditions and the following disclaimer in the documentation
** and/or other materials provided with the distribution.
**
** Subject to the terms and conditions of this license, each copyright holder
** and contributor hereby grants to those receiving rights under this license
** a perpetual, worldwide, non-exclusive, no-charge, royalty-free, irrevocable
** (except for failure to satisfy the conditions of this license) patent license
** to make, have made, use, offer to sell, sell, import, and otherwise transfer
** this software, where such license applies only to those patent claims, already
** acquired or hereafter acquired, licensable by such copyright holder or contributor
** that are necessarily infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright holders and
** non-copyrightable additions of contributors, in source or binary form) alone;
** or
**
** (b) combination of their Contribution(s) with the work of authorship to which
** such Contribution(s) was added by such copyright holder or contributor, if,
** at the time the Contribution is added, such addition causes such combination
** to be necessarily infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any copyright
** holder or contributor is granted under this license, whether expressly, by
** implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
** DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
** SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
** CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
** OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
** USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>

#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>

#include <amxo/amxo.h>

#include "bulkdata.h"
#include "bulkdata_actions.h"
#include "bulkdata_events.h"

#include "mock.h"
#include "test_common.h"
#include "test_report_generation.h"
#include "bulkdata_profile_parameter.h"
#include "bulkdata_profile_encoding.h"
#include "bulkdata_profile_json_encoding.h"
#include "bulkdata_profile_csv_encoding.h"

int test_report_setup(UNUSED void** state) {
    const char* odl_bulkdata = "tr181-bulkdata_reports.odl";
    const char* odl_device = "../common/test_device.odl";
    const char* odl_mqtt = "../common/tr181-mqtt.odl";
    const char* odl_deviceInfo = "../common/tr181-deviceInfo.odl";
    static const char* la_definition = "../common/tr181-localagent_definition.odl";
    static const char* la_defaults = "../common/tr181-localagent_mtp_enabled.odl";
    amxo_parser_t* parser = NULL;

    test_setup(NULL);
    capture_sigalrm();

    parser = test_get_parser();
    assert_int_equal(amxo_parser_parse_file(parser, odl_bulkdata, amxd_dm_get_root(mock_get_dm())), 0);
    assert_int_equal(amxo_parser_parse_file(parser, odl_device, amxd_dm_get_root(mock_get_dm())), 0);
    assert_int_equal(amxo_parser_parse_file(parser, odl_mqtt, amxd_dm_get_root(mock_get_dm())), 0);
    assert_int_equal(amxo_parser_parse_file(parser, odl_deviceInfo, amxd_dm_get_root(mock_get_dm())), 0);
    assert_int_equal(amxo_parser_parse_file(parser, la_definition, amxd_dm_get_root(mock_get_dm())), 0);
    assert_int_equal(amxo_parser_parse_file(parser, la_defaults, amxd_dm_get_root(mock_get_dm())), 0);
    return 0;
}

int test_report_teardown(UNUSED void** state) {
    go_to_future_ms(10000);
    test_teardown(NULL);
    return 0;
}

void test_generate_csv_report_ParameterPerColumn(UNUSED void** state) {
    amxc_var_t* var = NULL;
    amxc_var_t* var_json_data = NULL;
    amxc_var_t* var_json_report = NULL;
    amxd_object_t* profile = NULL;
    const cstring_t string = NULL;

    amxc_var_new(&var);
    get_bulkdata_profile("BulkData.Profile.csv_1.", "CSVEncoding.", var);
    assert_string_equal(GETP_CHAR(var, "0.0.ReportFormat"), "ParameterPerColumn");

    profile = amxd_dm_findf(mock_get_dm(), "BulkData.Profile.csv_1.");
    var_json_data = bulkdata_retrieve_parameters(profile, PROFILE_ENCODING_CSV);
    assert_non_null(var_json_data);

    var_json_report = bulkdata_csv_format_data(profile, var_json_data);
    amxc_var_cast(var_json_report, AMXC_VAR_ID_CSV_STRING);
    string = amxc_var_constcast(cstring_t, var_json_report);
    printf("CSV report '%s'\n", string);
    fflush(stdout);

    assert_string_equal(string, "ReportTimestamp,DeviceTimeEnable\r\n" \
                        "1747901699331,true\r\n");

    amxc_var_delete(&var_json_data);
    amxc_var_delete(&var_json_report);

    amxc_var_delete(&var);
}

void test_generate_csv_report_ParameterPerColumn_object(UNUSED void** state) {
    amxc_var_t* var = NULL;
    amxc_var_t* var_json_data = NULL;
    amxc_var_t* var_json_report = NULL;
    amxd_object_t* profile = NULL;
    const cstring_t string = NULL;

    amxc_var_new(&var);
    get_bulkdata_profile("BulkData.Profile.csv_2.", "CSVEncoding.", var);
    assert_string_equal(GETP_CHAR(var, "0.0.ReportFormat"), "ParameterPerColumn");

    get_bulkdata_profile("Device.Time.", NULL, var);
    printf("will dump Device.Time. \n");
    fflush(stdout);
    amxc_var_dump(var, 0);

    profile = amxd_dm_findf(mock_get_dm(), "BulkData.Profile.csv_2.");
    var_json_data = bulkdata_retrieve_parameters(profile, PROFILE_ENCODING_CSV);
    assert_non_null(var_json_data);

    var_json_report = bulkdata_csv_format_data(profile, var_json_data);
    assert_non_null(var_json_report);
    amxc_var_cast(var_json_report, AMXC_VAR_ID_CSV_STRING);
    string = amxc_var_constcast(cstring_t, var_json_report);
    assert_non_null(string);
    printf("CSV report '%s'\n", string);
    fflush(stdout);

    assert_string_equal(string, "ReportTimestamp,DeviceTimeObject,DeviceTimeObject\r\n" \
                        "1747901699331,Unsynchronized,true\r\n");

    amxc_var_delete(&var_json_data);
    amxc_var_delete(&var_json_report);

    amxc_var_delete(&var);
}

void test_generate_csv_report_ParameterPerRow(UNUSED void** state) {
    amxc_var_t* var = NULL;
    amxc_var_t* var_json_data = NULL;
    amxc_var_t* var_json_report = NULL;
    amxd_object_t* profile = NULL;
    const cstring_t string = NULL;

    amxc_var_new(&var);
    get_bulkdata_profile("BulkData.Profile.csv_3.", "CSVEncoding.", var);
    amxc_var_dump(var, 0);
    assert_string_equal(GETP_CHAR(var, "0.0.ReportFormat"), "ParameterPerRow");

    profile = amxd_dm_findf(mock_get_dm(), "BulkData.Profile.csv_3.");
    assert_non_null(profile);
    var_json_data = bulkdata_retrieve_parameters(profile, PROFILE_ENCODING_CSV);
    assert_non_null(var_json_data);

    var_json_report = bulkdata_csv_format_data(profile, var_json_data);
    assert_non_null(var_json_report);

    amxc_var_cast(var_json_report, AMXC_VAR_ID_CSV_STRING);
    string = amxc_var_constcast(cstring_t, var_json_report);
    assert_non_null(string);
    printf("CSV report '%s'\n", string);
    fflush(stdout);

    assert_string_equal(string, "ReportTimestamp,ParameterName,ParameterValue,ParameterType\r\n" \
                        "1747901699331,DeviceTimeEnable,true,boolean\r\n");

    amxc_var_delete(&var_json_data);
    amxc_var_delete(&var_json_report);

    amxc_var_delete(&var);
}

void test_generate_csv_report_ParameterPerRow_object(UNUSED void** state) {
    amxc_var_t* var = NULL;
    amxc_var_t* var_json_data = NULL;
    amxc_var_t* var_json_report = NULL;
    amxd_object_t* profile = NULL;
    const cstring_t string = NULL;

    amxc_var_new(&var);
    get_bulkdata_profile("BulkData.Profile.csv_4.", "CSVEncoding.", var);
    assert_string_equal(GETP_CHAR(var, "0.0.ReportFormat"), "ParameterPerRow");

    profile = amxd_dm_findf(mock_get_dm(), "BulkData.Profile.csv_4.");
    assert_non_null(profile);
    var_json_data = bulkdata_retrieve_parameters(profile, PROFILE_ENCODING_CSV);
    assert_non_null(var_json_data);

    var_json_report = bulkdata_csv_format_data(profile, var_json_data);
    assert_non_null(var_json_report);
    amxc_var_cast(var_json_report, AMXC_VAR_ID_CSV_STRING);

    string = amxc_var_constcast(cstring_t, var_json_report);
    assert_non_null(string);
    printf("CSV report '%s'\n", string);
    fflush(stdout);

    assert_string_equal(string, "ReportTimestamp,ParameterName,ParameterValue,ParameterType\r\n" \
                        "1747901699331,DeviceTimeObject,Unsynchronized,string\r\n" \
                        "1747901699331,DeviceTimeObject,true,boolean\r\n");

    amxc_var_delete(&var_json_data);
    amxc_var_delete(&var_json_report);

    amxc_var_delete(&var);
}


void test_generate_csv_report_ParameterPerColumn_empty_param_name(UNUSED void** state) {
    amxc_var_t* var = NULL;
    amxc_var_t* var_json_data = NULL;
    amxc_var_t* var_json_report = NULL;
    amxd_object_t* profile = NULL;
    const cstring_t string = NULL;

    amxc_var_new(&var);
    get_bulkdata_profile("BulkData.Profile.csv_5.", "CSVEncoding.", var);
    assert_string_equal(GETP_CHAR(var, "0.0.ReportFormat"), "ParameterPerColumn");

    profile = amxd_dm_findf(mock_get_dm(), "BulkData.Profile.csv_5.");
    assert_non_null(profile);
    var_json_data = bulkdata_retrieve_parameters(profile, PROFILE_ENCODING_CSV);
    assert_non_null(var_json_data);

    var_json_report = bulkdata_csv_format_data(profile, var_json_data);
    assert_non_null(var_json_report);
    amxc_var_cast(var_json_report, AMXC_VAR_ID_CSV_STRING);

    string = amxc_var_constcast(cstring_t, var_json_report);
    assert_non_null(string);
    printf("CSV report '%s'\n", string);
    fflush(stdout);

    assert_string_equal(string, "ReportTimestamp,Device.Time.Enable\r\n" \
                        "1747901699331,true\r\n");

    amxc_var_delete(&var_json_data);
    amxc_var_delete(&var_json_report);

    amxc_var_delete(&var);
}

void test_generate_csv_report_ParameterPerRow_empty_param_name(UNUSED void** state) {
    amxc_var_t* var = NULL;
    amxc_var_t* var_json_data = NULL;
    amxc_var_t* var_json_report = NULL;
    amxd_object_t* profile = NULL;
    const cstring_t string = NULL;

    amxc_var_new(&var);
    get_bulkdata_profile("BulkData.Profile.csv_6.", "CSVEncoding.", var);
    assert_string_equal(GETP_CHAR(var, "0.0.ReportFormat"), "ParameterPerRow");

    profile = amxd_dm_findf(mock_get_dm(), "BulkData.Profile.csv_6.");
    assert_non_null(profile);
    var_json_data = bulkdata_retrieve_parameters(profile, PROFILE_ENCODING_CSV);
    assert_non_null(var_json_data);

    var_json_report = bulkdata_csv_format_data(profile, var_json_data);
    assert_non_null(var_json_report);
    amxc_var_cast(var_json_report, AMXC_VAR_ID_CSV_STRING);

    string = amxc_var_constcast(cstring_t, var_json_report);
    assert_non_null(string);
    printf("CSV report '%s'\n", string);
    fflush(stdout);

    assert_string_equal(string, "ReportTimestamp,ParameterName,ParameterValue,ParameterType\r\n" \
                        "1747901699331,Device.Time.Enable,true,boolean\r\n" \
                        "1747901699331,Device.Time.Status,Unsynchronized,string\r\n");
    amxc_var_delete(&var_json_data);
    amxc_var_delete(&var_json_report);

    amxc_var_delete(&var);
}
