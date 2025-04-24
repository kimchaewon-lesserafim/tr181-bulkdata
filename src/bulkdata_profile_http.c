/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2024 SoftAtHome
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

#include <time.h>
#include <debug/sahtrace_macros.h>

#include "bulkdata.h"
#include "bulkdata_profile.h"
#include "bulkdata_profile_http.h"
#include "bulkdata_utils.h"
#include "bulkdata_profile_http_request_uri_parameter.h"
#include "filetransfer/filetransfer.h"

const char* days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
const char* months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

#define ME "http"

amxd_object_t* bulkdata_get_http_object(amxd_object_t* profile) {
    cstring_t path = amxd_object_get_path(profile, AMXD_OBJECT_NAMED);
    amxd_object_t* obj = amxd_dm_findf(bulkdata_get_dm(), "%s.HTTP.", path);
    free(path);
    return obj;
}

const cstring_t bulkdata_http_get_url(amxd_object_t* http) {
    return amxc_var_constcast(cstring_t, amxd_object_get_param_value(http, "URL"));
}

const cstring_t bulkdata_http_get_username(amxd_object_t* http) {
    return amxc_var_constcast(cstring_t, amxd_object_get_param_value(http, "Username"));
}

const cstring_t bulkdata_http_get_password(amxd_object_t* http) {
    return amxc_var_constcast(cstring_t, amxd_object_get_param_value(http, "Password"));
}

const csv_string_t bulkdata_http_get_compressions_supported(amxd_object_t* http) {
    return amxc_var_constcast(csv_string_t, amxd_object_get_param_value(http, "CompressionsSupported"));
}

const cstring_t bulkdata_http_get_compression(amxd_object_t* http) {
    return amxc_var_constcast(cstring_t, amxd_object_get_param_value(http, "Compression"));
}

const csv_string_t bulkdata_http_get_method_supported(amxd_object_t* http) {
    return amxc_var_constcast(csv_string_t, amxd_object_get_param_value(http, "MethodsSupported"));
}

const cstring_t bulkdata_http_get_method(amxd_object_t* http) {
    return amxc_var_constcast(cstring_t, amxd_object_get_param_value(http, "Method"));
}

bool bulkdata_http_get_use_date_header(amxd_object_t* http) {
    return amxd_object_get_value(bool, http, "UseDateHeader", NULL);
}

bool bulkdata_http_get_retry_enable(amxd_object_t* http) {
    return amxd_object_get_value(bool, http, "RetryEnable", NULL);
}

uint32_t bulkdata_http_get_retry_minimum_wait_interval(amxd_object_t* http) {
    return amxd_object_get_value(uint32_t, http, "RetryMinimumWaitInterval", NULL);
}

uint32_t bulkdata_http_get_retry_interval_multiplier(amxd_object_t* http) {
    return amxd_object_get_value(uint32_t, http, "RetryIntervalMultiplier", NULL);
}

bool bulkdata_http_get_persist_across_reboot(amxd_object_t* http) {
    return amxd_object_get_value(bool, http, "PersistAcrossReboot", NULL);
}

static void http_request_cleanup(http_request_t* http_request) {
    when_null_trace(http_request, exit, ERROR, "http_request is null");
    when_null_trace(http_request->params, exit, ERROR, "params are null");

    amxc_string_delete(&http_request->params->url);
    free(http_request->params->alias);
    free(http_request->params->username);
    free(http_request->params->password);
    free(http_request->params->method);
    free(http_request->params->compression);
    free(http_request->params->ca_certificate);
    free(http_request->params->encoding);
    free(http_request->params->report_format);
    free(http_request->params);
    http_request->params = NULL;

exit:
    free(http_request);
    http_request = NULL;
}

static int http_request_set_header(ftx_request_t* request, http_request_t* http_request) {
    int ret = -1;
    amxc_string_t header_str;
    amxc_string_init(&header_str, 0);
    when_null(request, exit);
    when_null(http_request, exit);
    when_null(http_request->params, exit);

    // encoding
    if(strncmp(http_request->params->encoding, "JSON", sizeof("JSON")) == 0) {
        when_failed_trace(ftx_request_set_http_header(request, "Content-Type", "application/json"), exit, ERROR, "Could not set Content Type");
    } else if(strncmp(http_request->params->encoding, "CSV", sizeof("CSV")) == 0) {
        when_failed_trace(ftx_request_set_http_header(request, "Content-Type", "application/csv"), exit, ERROR, "Could not set Content Type");
    }

    when_failed_trace(ftx_request_set_http_header(request, "BBF-Report-Format", http_request->params->report_format), exit, ERROR, "Could not set reportFormat");

    // compression
    if(strncmp(http_request->params->compression, "GZIP", sizeof("GZIP")) == 0) {
        when_failed(ftx_request_set_http_header(request, "Content-Encoding", "gzip"), exit);
    }

    if(true == http_request->params->user_date_header) {
        time_t t;
        struct tm tm;
        time(&t);
        gmtime_r(&t, &tm);

        amxc_string_setf(&header_str, "%s, %d %s %d %02d:%02d:%02d GMT",
                         days[tm.tm_wday],
                         tm.tm_mday,
                         months[tm.tm_mon],
                         1900 + tm.tm_year,
                         tm.tm_hour,
                         tm.tm_min,
                         tm.tm_sec);
        when_failed(ftx_request_set_http_header(request, "Date", amxc_string_get(&header_str, 0)), exit);
    }
    ret = 0;
exit:

    amxc_string_clean(&header_str);
    return ret;
}

static bool response_cb(ftx_request_t* req, void* userdata) {
    amxc_var_t* req_data = NULL;
    const cstring_t object_path = NULL;
    ftx_error_code_t error_code = ftx_error_code_no_error;

    when_null(req, exit);
    when_null(userdata, exit);
    error_code = ftx_request_get_error_code(req);
    req_data = (amxc_var_t*) userdata;
    when_null(req_data, exit);
    object_path = GET_CHAR(req_data, "path");
    when_null(object_path, exit);
    when_null(req_data, exit);
    if(error_code != ftx_error_code_no_error) {
        SAH_TRACEZ_ERROR(ME, "error code: (%u) reason: %s", error_code, ftx_request_get_error_reason(req));
    } else {
        SAH_TRACEZ_INFO(ME, "http request sent successfully for profile '%s'", object_path);
    }

exit:
    amxc_var_delete(&req_data);
    ftx_request_delete(&req);
    return true;
}

static amxd_status_t http_request_perform(http_request_t* http_request, amxc_string_t* str, amxc_var_t* ret, cstring_t profile_instance_path) {
    amxd_status_t status = amxd_status_unknown_error;
    when_null_trace(http_request, exit, ERROR, "http request pointer is null");
    when_null_trace(str, exit, ERROR, "string is null");
    when_null_trace(ret, exit, ERROR, "variant is null");
    when_null_trace(profile_instance_path, exit, ERROR, "object path is null");
    ftx_request_t* request = NULL;
    amxc_var_t* userdata = NULL;

    amxc_var_new(&userdata);
    amxc_var_set_type(userdata, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, userdata, "url", amxc_string_get(http_request->params->url, 0));
    amxc_var_add_key(cstring_t, userdata, "path", profile_instance_path);

    when_failed_trace(ftx_request_new(&request, ftx_request_type_stream, response_cb), fail, ERROR, "Could not allocate memory.");
    when_failed_trace(ftx_request_set_url(request, amxc_string_get(http_request->params->url, 0)), fail, ERROR, "URL does not set.");
    if((http_request->params->username) && (http_request->params->username[0] != '\0') && (http_request->params->password) && (http_request->params->password[0] != '\0')) {
        when_failed_trace(ftx_request_set_credentials(request, ftx_authentication_any, http_request->params->username, http_request->params->password), fail, ERROR, "Credentials Error.");
    }
    when_failed_trace(ftx_request_set_data(request, (void*) userdata), fail, ERROR, "Could not set userdata.");
    when_failed_trace(ftx_request_set_data_stream(request, amxc_string_get(str, 0)), fail, ERROR, "Could not set stream data.");
    when_failed_trace(http_request_set_header(request, http_request), fail, ERROR, "Could not set header");
    if(strncmp(http_request->params->method, "POST", strlen("POST")) == 0) {
        when_failed_trace(ftx_request_set_upload_method(request, ftx_upload_method_post), fail, ERROR, "Could not set upload method.");
    } else {
        when_failed_trace(ftx_request_set_upload_method(request, ftx_upload_method_put), fail, ERROR, "Could not set upload method.");
    }
    when_failed_trace(ftx_request_send(request), fail, ERROR, "The send request failed.");
    status = amxd_status_ok;

exit:
#ifdef UNIT_TEST
    //  todo: a tmp solution until checking why in function "__wrap_ftx_request_send" the userdata is NULL ?
    amxc_var_delete(&userdata);
#endif
    return status;

fail:
    amxc_var_delete(&userdata);
    ftx_request_delete(&request);
    return status;
}

static amxd_status_t http_request_init(http_request_t* http_request, amxd_object_t* profile) {
    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_t* http = NULL;
    const char* alias = NULL;
    const char* encoding = NULL;
    char* url = NULL;
    char* password = NULL;
    char* username = NULL;
    char* method = NULL;
    char* compression = NULL;
    char* ca_certificate = NULL;
    char* report_format = NULL;
    bool user_date_header = false;
    when_null_trace(profile, exit, ERROR, "profile is null!");

    alias = bulkdata_profile_get_alias(profile);
    encoding = bulkdata_profile_get_encoding_type(profile);
    http = amxd_object_get_child(profile, "HTTP");
    when_null_trace(http, exit, ERROR, "http object is not found!");

    url = amxd_object_get_value(cstring_t, http, "URL", &status);
    when_failed_trace(status, exit, ERROR, "failed to get URL");
    password = amxd_object_get_value(cstring_t, http, "Password", &status);
    when_failed_trace(status, exit, ERROR, "failed to get Password");
    username = amxd_object_get_value(cstring_t, http, "Username", &status);
    when_failed_trace(status, exit, ERROR, "failed to get Username");
    method = amxd_object_get_value(cstring_t, http, "Method", &status);
    when_failed_trace(status, exit, ERROR, "failed to get Method");
    compression = amxd_object_get_value(cstring_t, http, "Compression", &status);
    when_failed_trace(status, exit, ERROR, "failed to get Compression");
    user_date_header = amxd_object_get_value(bool, http, "UseDateHeader", &status);
    when_failed_trace(status, exit, ERROR, "failed to get UseDateHeader");
    ca_certificate = amxd_object_get_value(cstring_t, http, "CACertificate", &status);
    when_failed_trace(status, exit, ERROR, "failed to get CACertificate");
    if(strncmp(encoding, "JSON", strlen("JSON")) == 0) {
        report_format = amxd_object_get_value(cstring_t, amxd_object_get_child(profile, "JSONEncoding"), "ReportFormat", &status);
    } else if(strncmp(encoding, "CSV", strlen("CSV")) == 0) {
        report_format = amxd_object_get_value(cstring_t, amxd_object_get_child(profile, "CSVEncoding"), "ReportFormat", &status);
    } else {
        status = amxd_status_unknown_error;
    }
    when_failed_trace(status, exit, ERROR, "failed to get ReportFormat for encoding %s", encoding);

    http_request->params->alias = strdup(alias);
    http_request->params->encoding = strdup(encoding);
    amxc_string_append(http_request->params->url, url, strlen(url));
    http_request->params->username = strdup(username);
    http_request->params->password = strdup(password);
    http_request->params->method = strdup(method);
    http_request->params->compression = strdup(compression);
    http_request->params->user_date_header = user_date_header;
    http_request->params->ca_certificate = strdup(ca_certificate);
    http_request->params->report_format = strdup(report_format);

    status = amxd_status_ok;

exit:
    free(url);
    free(username);
    free(password);
    free(method);
    free(compression);
    free(ca_certificate);
    free(report_format);
    return status;
}

static size_t bulkdata_profile_http_prepare_data(http_request_t* http_request, amxc_var_t* data, amxc_string_t* ouput) {
    size_t res = 0;
    const char* string = NULL;
    when_null_trace(ouput, exit, ERROR, "output is null!");
    when_null_trace(data, exit, ERROR, "data is null!");
    when_null_trace(http_request, exit, ERROR, "http_request is null!");
    when_null_trace(http_request->params, exit, ERROR, "params is null!");
    when_str_empty_trace(http_request->params->encoding, exit, ERROR, "encoding is empty!");
    when_str_empty_trace(http_request->params->compression, exit, ERROR, "compression is empty!");

    if(strncmp(http_request->params->encoding, "JSON", sizeof("JSON")) == 0) {
        amxc_var_cast(data, AMXC_VAR_ID_JSON);
        string = amxc_var_constcast(jstring_t, data);
        when_str_empty_trace(string, exit, ERROR, "string to be send is empty");
    } else if(strncmp(http_request->params->encoding, "CSV", sizeof("CSV")) == 0) {
        amxc_var_cast(data, AMXC_VAR_ID_CSV_STRING);
        string = amxc_var_constcast(csv_string_t, data);
        when_str_empty_trace(string, exit, ERROR, "string to be send is empty");
    } else {
        goto exit;
    }

    res = strlen(string);
    amxc_string_append(ouput, string, res);

    if(strncmp(http_request->params->compression, "GZIP", sizeof("GZIP")) == 0) {
        // todo
    }

exit:
    return res;
}

int bulkdata_profile_http_send_data(amxd_object_t* profile, amxc_var_t* json) {
    amxc_var_t http_response;
    amxd_status_t status = amxd_status_unknown_error;
    http_request_t* http_request = NULL;
    amxc_string_t data_to_send;
    size_t data_to_send_len = 0;
    cstring_t path = NULL;
    amxd_object_t* uri_params = NULL;

    amxc_string_init(&data_to_send, 0);
    amxc_var_init(&http_response);
    http_request = (http_request_t*) calloc(1, sizeof(http_request_t));
    when_null_trace(http_request, exit, ERROR, "memory allocation failed");
    http_request->params = (http_fields_t*) calloc(1, sizeof(http_fields_t));
    when_null_trace(http_request->params, exit, ERROR, "memory allocation failed");
    amxc_string_new(&http_request->params->url, 0);

    status = http_request_init(http_request, profile);
    when_failed_trace(status, exit, ERROR, "http init request failed");

    uri_params = bulkdata_get_request_uri_parameter_object(bulkdata_get_http_object(profile));
    status = bulkdata_request_uri_parameter_get_full_url(uri_params, http_request->params->url);
    when_failed_trace(status, exit, ERROR, "Unable to get the url");

    data_to_send_len = bulkdata_profile_http_prepare_data(http_request, json, &data_to_send);
    when_true_trace((data_to_send_len == 0), exit, ERROR, "error: Data to be sent empty, so be ignored");

    path = amxd_object_get_path(profile, AMXD_OBJECT_NAMED);
    status = http_request_perform(http_request, &data_to_send, &http_response, path);
    when_failed_trace(status, exit, ERROR, "sending http request failed");

exit:
    free(path);
    amxc_string_clean(&data_to_send);
    http_request_cleanup(http_request);
    amxc_var_clean(&http_response);
    return status;
}

