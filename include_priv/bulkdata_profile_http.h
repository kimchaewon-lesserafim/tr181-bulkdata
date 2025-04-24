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

#if !defined(__BULKDATA_PROFILE_HTTP_H__)
#define __BULKDATA_PROFILE_HTTP_H__

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct {
    char* alias;
    amxc_string_t* url;
    char* username;
    char* password;
    char* method;
    char* compression;
    char* ca_certificate;
    char* encoding;
    char* report_format;
    bool user_date_header;
} http_fields_t;

typedef struct {
    http_fields_t* params;
} http_request_t;

amxd_object_t* bulkdata_get_http_object(amxd_object_t* profile);
const cstring_t bulkdata_http_get_url(amxd_object_t* http);
const cstring_t bulkdata_http_get_username(amxd_object_t* http);
const cstring_t bulkdata_http_get_password(amxd_object_t* http);
const csv_string_t bulkdata_http_get_compressions_supported(amxd_object_t* http);
const cstring_t bulkdata_http_get_compression(amxd_object_t* http);
const csv_string_t bulkdata_http_get_method_supported(amxd_object_t* http);
const cstring_t bulkdata_http_get_method(amxd_object_t* http);
bool bulkdata_http_get_use_date_header(amxd_object_t* http);
bool bulkdata_http_get_retry_enable(amxd_object_t* http);
uint32_t bulkdata_http_get_retry_minimum_wait_interval(amxd_object_t* http);
uint32_t bulkdata_http_get_retry_interval_multiplier(amxd_object_t* http);
bool bulkdata_http_get_persist_across_reboot(amxd_object_t* http);

int bulkdata_profile_http_send_data(amxd_object_t* profile, amxc_var_t* json);

#ifdef __cplusplus
}
#endif

#endif // __BULKDATA_PROFILE_HTTP_H__