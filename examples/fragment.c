/*
 * Copyright © 2015 QFish <im@qfi.sh>
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 * Author: QFish <im@qfi.sh>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "katana.h"

#define StopWatchBegin(begin) struct timespec t1; timespec_get(&t1, TIME_UTC);
#define StopWatchEnd(begin) struct timespec t2; timespec_get(&t2, TIME_UTC); \
    printf("<" #begin "> costs %ldms.\n", (t2.tv_sec - t1.tv_sec) * 1000L + (t2.tv_nsec - t1.tv_nsec) / 1000000L);

static void help() {
    printf("Usage: fragment \"<fragment css string>\" <mode>.\n");
    printf("Mode: 0:Stylesheet\n");
    printf("      1:Rule\n");
    printf("      2:KeyframeRule\n");
    printf("      3:KeyframeKeyList\n");
    printf("      4:MediaList\n");
    printf("      5:Value\n");
    printf("      6:Selector\n");
    printf("      7:DeclarationList\n");
    printf("      8:Declaration\n");
}

// export PKG_CONFIG_PATH=/usr/share/pkgconfig:/usr/lib/pkgconfig:/usr/local/lib/pkgconfig
// gcc examples/fragment.c `pkg-config --cflags --libs katana` -o fragment
// ./fragment "selector {property:value}" 0;

int main(int argc, const char * argv[]) {
    
    if (argc != 3) {
        help();
        exit(0);
    }
    
    const char * s = argv[1]; // "@import url(xxx);";
    if (argv[2][0] < '0' || argv[2][0] > '8' || argv[2][1] != '\0') {
        help();
        return 1;
    }
    KatanaParserMode m = (KatanaParserMode)(argv[2][0] - '0');
    StopWatchBegin(KatanaParseFile);
    KatanaOutput* output = katana_parse(s, strlen(s), m);
    StopWatchEnd(KatanaParseFile);
    katana_dump_output(output);
    katana_destroy_output(output);
    return 0;
}
