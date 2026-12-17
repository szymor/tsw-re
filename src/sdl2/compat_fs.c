/* SDL3's files, folders and dates, which SDL 2 does not have: POSIX. */
#define _POSIX_C_SOURCE 200809L
#define TSW_SDL2_NO_MAP
#include "compat.h"

#include <dirent.h>
#include <errno.h>
#include <langinfo.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static bool fail(const char *what, const char *path)
{
    SDL_SetError("%s '%s': %s", what, path, strerror(errno));
    return false;
}

bool SDL_GetPathInfo(const char *path, SDL_PathInfo *info)
{
    struct stat st;
    if (stat(path, &st) != 0)
        return fail("stat", path);
    if (info) {
        info->type = S_ISREG(st.st_mode) ? SDL_PATHTYPE_FILE
                   : S_ISDIR(st.st_mode) ? SDL_PATHTYPE_DIRECTORY
                                         : SDL_PATHTYPE_OTHER;
        info->size = (Uint64)st.st_size;
        info->modify_time = (SDL_Time)st.st_mtim.tv_sec * 1000000000 +
                            st.st_mtim.tv_nsec;
    }
    return true;
}

static bool make_dir(const char *path)
{
    if (mkdir(path, 0777) == 0)
        return true;
    int why = errno;
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
        return true;
    errno = why;
    return fail("mkdir", path);
}

bool SDL_CreateDirectory(const char *path)
{
    if (!path || !*path)
        return SDL_SetError("mkdir: no path") == 0;
    char *copy = SDL_strdup(path);
    if (!copy)
        return false;
    bool ok = true;
    for (char *p = copy + 1; ok && *p; p++) {
        if (*p != '/')
            continue;
        *p = '\0';
        ok = make_dir(copy);
        *p = '/';
    }
    ok = ok && make_dir(copy);
    SDL_free(copy);
    return ok;
}

bool SDL_RenamePath(const char *from, const char *to)
{
    return rename(from, to) == 0 || fail("rename", from);
}

bool SDL_RemovePath(const char *path)
{
    return remove(path) == 0 || errno == ENOENT || fail("remove", path);
}

bool SDL_EnumerateDirectory(const char *path,
                            SDL_EnumerateDirectoryCallback callback,
                            void *user)
{
    DIR *d = opendir(path);
    if (!d)
        return fail("opendir", path);
    SDL_EnumerationResult result = SDL_ENUM_CONTINUE;
    struct dirent *e;
    while (result == SDL_ENUM_CONTINUE && (e = readdir(d)) != NULL)
        if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0)
            result = callback(user, path, e->d_name);
    closedir(d);
    return result != SDL_ENUM_FAILURE;
}

typedef struct {
    char *chars;                /* the names, each with its NUL */
    size_t len, cap;
    int count;
} Names;

static SDL_EnumerationResult SDLCALL add_name(void *user, const char *dir,
                                              const char *name)
{
    (void)dir;
    Names *n = user;
    size_t len = strlen(name) + 1;
    if (n->len + len > n->cap) {
        size_t cap = (n->cap + len) * 2;
        char *bigger = SDL_realloc(n->chars, cap);
        if (!bigger)
            return SDL_ENUM_FAILURE;
        n->chars = bigger;
        n->cap = cap;
    }
    memcpy(n->chars + n->len, name, len);
    n->len += len;
    n->count++;
    return SDL_ENUM_CONTINUE;
}

char **SDL_GlobDirectory(const char *path, const char *pattern, Uint32 flags,
                         int *count)
{
    (void)flags;
    if (count)
        *count = 0;
    if (pattern && strcmp(pattern, "*") != 0) {
        SDL_SetError("SDL_GlobDirectory: only \"*\" in the SDL 2 build");
        return NULL;
    }
    Names n = { 0 };
    char **out = NULL;
    if (SDL_EnumerateDirectory(path, add_name, &n)) {
        size_t head = ((size_t)n.count + 1) * sizeof(char *);
        out = SDL_malloc(head + n.len);
        if (out) {
            char *s = (char *)out + head;
            if (n.len)
                memcpy(s, n.chars, n.len);
            for (int i = 0; i < n.count; i++) {
                out[i] = s;
                s += strlen(s) + 1;
            }
            out[n.count] = NULL;
            if (count)
                *count = n.count;
        }
    }
    SDL_free(n.chars);
    return out;
}

/* SDL3 keeps the path, SDL 2 gives a new copy each time. */
const char *tsw2_base_path(void)
{
    static char *base;
    if (!base)
        base = SDL_GetBasePath();
    return base;
}

size_t SDL_WriteIO(SDL_IOStream *io, const void *data, size_t len)
{
    return len ? SDL_RWwrite(io, data, 1, len) : 0;
}

bool SDL_CloseIO(SDL_IOStream *io)
{
    return SDL_RWclose(io) == 0;
}

bool SDL_GetCurrentTime(SDL_Time *ticks)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
        return false;
    *ticks = (SDL_Time)ts.tv_sec * 1000000000 + ts.tv_nsec;
    return true;
}

bool SDL_TimeToDateTime(SDL_Time ticks, SDL_DateTime *dt, bool local)
{
    time_t sec = (time_t)(ticks / 1000000000);
    int nsec = (int)(ticks % 1000000000);
    if (nsec < 0) {
        nsec += 1000000000;
        sec--;
    }
    struct tm tm;
    if (!(local ? localtime_r(&sec, &tm) : gmtime_r(&sec, &tm)))
        return false;
    *dt = (SDL_DateTime){ .year = tm.tm_year + 1900, .month = tm.tm_mon + 1,
                          .day = tm.tm_mday, .hour = tm.tm_hour,
                          .minute = tm.tm_min, .second = tm.tm_sec,
                          .nanosecond = nsec, .day_of_week = tm.tm_wday };
    return true;
}

/* As SDL3 does it: the order of the day, month and year in the program's
 * LC_TIME format, and whether its clock has AM/PM. */
bool SDL_GetDateTimeLocalePreferences(SDL_DateFormat *df, SDL_TimeFormat *tf)
{
    if (df) {
        bool found = false;
        for (const char *s = nl_langinfo(D_FMT); *s && !found; s++) {
            if (*s != '%' || !*++s)
                continue;
            found = true;
            switch (*s) {
            case 'Y': case 'y': case 'F': case 'C':
                *df = SDL_DATE_FORMAT_YYYYMMDD;
                break;
            case 'd': case 'e':
                *df = SDL_DATE_FORMAT_DDMMYYYY;
                break;
            case 'm': case 'b': case 'B': case 'h': case 'D':
                *df = SDL_DATE_FORMAT_MMDDYYYY;
                break;
            default:
                found = false;
                break;
            }
        }
    }
    if (tf) {
        *tf = SDL_TIME_FORMAT_24HR;
        const char *s = nl_langinfo(T_FMT);
        if (strstr(s, "%I") || strstr(s, "%l") || strstr(s, "%r") ||
            strstr(s, "%p"))
            *tf = SDL_TIME_FORMAT_12HR;
    }
    return true;
}
