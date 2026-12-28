/* Minimal response formatting helpers; these do not implement an HTTP server. */
#include <stdio.h>
#include <time.h>

static int response_header(char *buffer, usize capacity, const char *status,
                           usize body_length, const char *extra, bool no_content) {
    char date[64], date_header[80] = "";
    time_t now = time(NULL);
    struct tm utc;
    if (now != (time_t)-1 && gmtime_r(&now, &utc) &&
        strftime(date, sizeof(date), "%a, %d %b %Y %H:%M:%S GMT", &utc))
        snprintf(date_header, sizeof(date_header), "Date: %s\r\n", date);
    if (no_content)
        return snprintf(buffer, capacity, "HTTP/1.1 %s\r\n%sConnection: close\r\n\r\n", status, date_header);
    return snprintf(buffer, capacity,
        "HTTP/1.1 %s\r\n%sContent-Length: %zu\r\nContent-Type: text/plain; charset=utf-8\r\n%sConnection: close\r\n\r\n",
        status, date_header, body_length, extra);
}
