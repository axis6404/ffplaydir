#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <libgen.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>
#include <ctype.h>
#include <poll.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>

#define MAX_FILES 10000

typedef struct {
    int x;
    int y;
    int width;
    int height;
    int is_fullscreen;
    int is_above;
} WindowState;

const char *allowed_extensions[] = {".mp4", ".mkv", ".avi", ".webm", ".mov", ".wmv", ".ts", ".m2ts", ".mts", ".m4v", ".flv", ".f4v", ".3gp", ".3g2", ".asf", ".mpg", ".mpeg", ".m1v", ".m2v", ".vob", ".rm", ".rmvb", ".divx", ".ogv", ".iso"};
const int ext_count = sizeof(allowed_extensions) / sizeof(allowed_extensions[0]);


// コマンドが存在するかチェックする関数
// 存在すれば 1 (真)、存在しなければ 0 (偽) を返す
int check_command_exists(const char *cmd) {
    char check_str[256];

    // command -v を使ってサイレントにチェック
    snprintf(check_str, sizeof(check_str), "command -v %s > /dev/null 2>&1", cmd);

    // system() の戻り値が 0 ならコマンドが存在する
    return (system(check_str) == 0);
}

int resolve_and_chdir(const char *input_path, char **dir_path_out, char **target_file_out) {
    struct stat path_stat;
    if (stat(input_path, &path_stat) != 0) {
        perror("Error: Cannot access input path");
        return -1;
    }

    char *path_copy1 = strdup(input_path);
    char *path_copy2 = strdup(input_path);
    if (!path_copy1 || !path_copy2) {
        free(path_copy1); free(path_copy2);
        return -1;
    }

    if (S_ISDIR(path_stat.st_mode)) {
        *dir_path_out = path_copy1;
        *target_file_out = strdup("");
        free(path_copy2);
    } else if (S_ISREG(path_stat.st_mode)) {
        *dir_path_out = strdup(dirname(path_copy1));
        *target_file_out = strdup(basename(path_copy2));
        free(path_copy1); free(path_copy2);
    } else {
        fprintf(stderr, "Error: Unsupported path type.\n");
        free(path_copy1); free(path_copy2);
        return -1;
    }

    if (chdir(*dir_path_out) != 0) {
        perror("Error: Cannot change directory");
        return -1;
    }

    return 0;
}

int is_video_file(const char *filename) {
    const char *ext = strrchr(filename, '.');
    if (!ext) return 0;

    for (int i = 0; i < ext_count; i++) {
        if (strcasecmp(ext, allowed_extensions[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int scan_video_files(char **files) {
    DIR *d = opendir(".");
    if (!d) {
        perror("Error: Cannot open directory");
        return -1;
    }

    int file_count = 0;
    struct dirent *dir;
    while ((dir = readdir(d)) != NULL) {
        if (dir->d_type == DT_REG && is_video_file(dir->d_name)) {
            files[file_count] = strdup(dir->d_name);
            if (!files[file_count]) {
                closedir(d);
                return -1;
            }
            file_count++;
            if (file_count >= MAX_FILES) break;
        }
    }
    closedir(d);
    return file_count;
}

int compare_versions(const void *a, const void *b) {
    return strverscmp(*(const char **)a, *(const char **)b);
}

// 大文字小文字を区別しない、完全なAlphanumeric（自然順）ソート関数
int natural_case_insensitive_compare(const void *a, const void *b) {
    const char *pa = *(const char **)a;
    const char *pb = *(const char **)b;

    while (*pa && *pb) {
        // 両方が数字の場合、数値として比較する
        if (isdigit((unsigned char)*pa) && isdigit((unsigned char)*pb)) {
            unsigned long long num_a = strtoull(pa, (char **)&pa, 10);
            unsigned long long num_b = strtoull(pb, (char **)&pb, 10);
            if (num_a != num_b) {
                return (num_a > num_b) ? 1 : -1;
            }
        } else {
            // アルファベットは大文字小文字を無視して比較
            char ca = tolower((unsigned char)*pa);
            char cb = tolower((unsigned char)*pb);
            if (ca != cb) {
                return (ca > cb) ? 1 : -1;
            }
            pa++;
            pb++;
        }
    }

    // 文字列の長さが異なる場合の処理
    if (*pa) return 1;
    if (*pb) return -1;
    return 0;
}

int find_start_index(char **files, int file_count, const char *target_file) {
    if (target_file == NULL || strlen(target_file) == 0) {
        return 0; // ファイル指定がない場合は先頭から
    }

    for (int i = 0; i < file_count; i++) {
        if (strcmp(files[i], target_file) == 0) {
            return i; // 一致するファイル名を発見
        }
    }

    return 0; // 万が一見つからなかった場合のセーフティ
}

void build_ffplay_args(char **args, WindowState *state, const char *filename,
                        char *left_str, char *top_str, char *width_str, char *height_str) {
    int a = 0;

    // ★ mainから移動： stdbuf と xtrace を引数の先頭に格納する
    args[a++] = "stdbuf";
    args[a++] = "-oL";
    args[a++] = "xtrace";

    // ここから元のffplay引数
    snprintf(left_str, 16, "%d", state->x);
    snprintf(top_str, 16, "%d", state->y);

    args[a++] = "ffplay";
    args[a++] = "-autoexit";
    args[a++] = "-loglevel";
    args[a++] = "fatal";
    args[a++] = "-left"; args[a++] = left_str;
    args[a++] = "-top";  args[a++] = top_str;

    if (state->is_above) {
        args[a++] = "-alwaysontop";
    }

    if (state->is_fullscreen) {
        args[a++] = "-fs";
    } else {
        snprintf(width_str, 16, "%d", state->width);
        snprintf(height_str, 16, "%d", state->height);
        args[a++] = "-x"; args[a++] = width_str;
        args[a++] = "-y"; args[a++] = height_str;
    }

    args[a++] = (char *)filename;
    args[a++] = NULL;
}


// X11のエラーを横取りして、プログラムの強制終了を防ぐ関数
int handle_x11_errors(Display *display, XErrorEvent *error) {
    // BadWindow (エラーコード 3) などの場合は無視して続行する
    if (error->error_code == BadWindow || error->error_code == BadDrawable) {
        return 0;
    }
    // それ以外の深刻なエラーは通常通り表示（必要に応じて）
    return 0;
}

Window find_window_by_pid(Display *display, Window local_window, unsigned long pid) {
    XErrorHandler old_handler = XSetErrorHandler(handle_x11_errors);

    Atom atom_pid = XInternAtom(display, "_NET_WM_PID", True);
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop_to_return = NULL;
    Window match = None;

    // ★ デバッグ: 今スキャンしているウィンドウIDを16進数で表示
  //  printf("[DBG-TRACE] 🔍 Checking Window: 0x%lx\n", (unsigned long)local_window);

    // アプリ名（クラス名）も同時に調べて表示する
    XClassHint chint;
    if (XGetClassHint(display, local_window, &chint)) {
 //       printf("[DBG-TRACE]   └── Class Name: %s, Class: %s\n",
 //              chint.res_name ? chint.res_name : "NULL",
 //              chint.res_class ? chint.res_class : "NULL");
        if (chint.res_name) XFree(chint.res_name);
        if (chint.res_class) XFree(chint.res_class);
    }

    if (atom_pid != None && XGetWindowProperty(display, local_window, atom_pid, 0, 1, False, XA_CARDINAL,
                           &actual_type, &actual_format, &nitems, &bytes_after, &prop_to_return) == Success) {
        if (prop_to_return) {
            unsigned long w_pid = *((unsigned long *)prop_to_return);
            XFree(prop_to_return);

            // ★ デバッグ: ウィンドウが持っていた本物のPIDと、探しているPIDを並べて表示
  //          printf("[DBG-TRACE]   └── _NET_WM_PID: %lu (Target PID is: %lu)\n", w_pid, pid);

            if (w_pid == pid) {
                // 1. WM_STATE の存在チェック
                Atom wm_state = XInternAtom(display, "WM_STATE", True);
                Atom act_type;
                int act_fmt;
                unsigned long n_items, b_after;
                unsigned char *prop_state = NULL;
                int has_wm_state = 0;

                if (wm_state != None && XGetWindowProperty(display, local_window, wm_state, 0, 1, False, AnyPropertyType,
                                       &act_type, &act_fmt, &n_items, &b_after, &prop_state) == Success) {
                    if (prop_state) {
                        has_wm_state = 1;
                        XFree(prop_state);
                    }
                }

                // 2. 画面に表示されているか（IsViewable）のチェック
                XWindowAttributes wa;
                XGetWindowAttributes(display, local_window, &wa);

                // 「WM_STATEを持ち」かつ「状態がIsViewable（可視）」である場合のみ本物とみなす
                if (has_wm_state && wa.map_state == IsViewable) {
                    printf("[DBG-TRACE]   🎉 TRUE MATCH FOUND! Window 0x%lx is visible and matches PID %lu\n", (unsigned long)local_window, pid);
                    XSetErrorHandler(old_handler);
                    return local_window;
                } else {
                    // 条件を満たさないダミー（0x4000002など）はログを出してスルーする
                    // printf("[DBG-TRACE]   ⏩ Ignoring dummy/invisible window: 0x%lx\n", (unsigned long)local_window);
                }
            }
        } else {
       //     printf("[DBG-TRACE]   └── _NET_WM_PID: NULL (No PID stamped on this window)\n");
        }
    }

    Window root_return, parent_return;
    Window *children_return;
    unsigned int nchildren;

    if (XQueryTree(display, local_window, &root_return, &parent_return, &children_return, &nchildren)) {
        // ★ デバッグ: このウィンドウの下に何個の子供ウィンドウがぶら下がっているか表示
        if (nchildren > 0) {
 //           printf("[DBG-TRACE]   └── 📂 Digging into %u children of 0x%lx...\n", nchildren, (unsigned long)local_window);
        }
        for (unsigned int i = 0; i < nchildren; i++) {
            match = find_window_by_pid(display, children_return[i], pid);
            if (match != None) break;
        }
        if (children_return) XFree(children_return);
    }

    XSetErrorHandler(old_handler);
    return match;
}

/**
 * @brief 外部バッファを使い、パイプ（非ブロッキング）を高速に空にしながら指定時間待機する関数
 * @param fd         監視・フラッシュするパイプのファイルディスクリプタ（例：pipefd）
 * @param buf        mallocで確保されたバッファへのポインタ（xtrace_buf）
 * @param buf_size   バッファの全体サイズ（例：512 * 1024）
 * @param timeout_ms 待機したい時間（ミリ秒単位。例：20）
 */
void wait_and_flush_pipe(int fd, char *buf, size_t buf_size, int timeout_ms) {
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLIN;

    // 開始時刻（モノトニック時間）を記録
    struct timespec start_time, current_time;
    clock_gettime(CLOCK_MONOTONIC, &start_time);

    int remaining_ms = timeout_ms;

    // 正確な残り時間が0になるまでループ
    while (remaining_ms > 0) {
        pfd.revents = 0;
        int ret = poll(&pfd, 1, remaining_ms);

        if (ret > 0) {
            // パイプにデータが届いた、または切断された
            if (pfd.revents & (POLLIN | POLLHUP)) {
                // 512KBの巨大バッファで、溜まったデータを一網打尽に吸い出す
                while (read(fd, buf, buf_size) > 0) {
                    // 何もしない（読み捨てるだけ）
                }
            }
        } else if (ret == 0) {
            // poll 自体がタイムアウト（残り時間をきっちり消費した）
            break;
        } else {
            // poll がシグナルなどで中断された場合はリトライ
            if (errno == EINTR) continue;
            break;
        }

        // 現在の時刻を取得して、正確な経過ミリ秒を計算
        clock_gettime(CLOCK_MONOTONIC, &current_time);

        long elapsed_sec = current_time.tv_sec - start_time.tv_sec;
        long elapsed_nsec = current_time.tv_nsec - start_time.tv_nsec;
        long elapsed_ms = (elapsed_sec * 1000) + (elapsed_nsec / 1000000);

        remaining_ms = timeout_ms - (int)elapsed_ms;
    }
}

/**
 * @brief CLOCK_MONOTONIC を使用し、指定時間いっぱい何度もパイプを安全に監視・照合する
 */
bool wait_and_check_pipe_poll_loop(int pipe_fd, char *buf, size_t buf_size, int timeout_ms) {
    struct pollfd pfd;
    pfd.fd = pipe_fd;
    pfd.events = POLLIN;

    // 開始時刻（モノトニック時間）を記録
    struct timespec start_time, current_time;
    clock_gettime(CLOCK_MONOTONIC, &start_time);

    int remaining_ms = timeout_ms;

    // 指定時間が経過するまで何度も繰り返す
    while (remaining_ms > 0) {
        pfd.revents = 0;

        // 残り時間（ミリ秒）だけ poll で待機
        int ret = poll(&pfd, 1, remaining_ms);

        if (ret > 0) {
            if (pfd.revents & (POLLIN | POLLHUP)) {
                ssize_t nbytes = read(pipe_fd, buf, buf_size - 1);

                if (nbytes > 0) {
                    buf[nbytes] = '\0';

                    // 精密判定
                    if (strstr(buf, "ClientMessage") &&
                        strstr(buf, "type=0x134(\"WM_PROTOCOLS\") data=0x35,0x01,0x00,0x00"))
                    {
                        return true;
                    }
                } else if (nbytes == 0) {
                    return false; // パイプ切断
                }
            }
        } else if (ret < 0) {
            return false; // poll エラー
        }

        // 現在の時刻を取得して、正確な経過ミリ秒を計算
        clock_gettime(CLOCK_MONOTONIC, &current_time);

        long elapsed_sec = current_time.tv_sec - start_time.tv_sec;
        long elapsed_nsec = current_time.tv_nsec - start_time.tv_nsec;
        // 秒とナノ秒を合算してミリ秒に変換
        long elapsed_ms = (elapsed_sec * 1000) + (elapsed_nsec / 1000000);

        remaining_ms = timeout_ms - (int)elapsed_ms;
    }

    return false;
}

/**
 * @brief xtraceのPIDからffplayの本当のPIDを取得する
 * @param xtrace_pid xtrace（親）プロセスのPID
 * @return pid_t     発見したffplayのPID（見つからない場合は xtrace_pid を返す）
 */
pid_t get_ffplay_pid(pid_t xtrace_pid) {
    char proc_path[256];
    snprintf(proc_path, sizeof(proc_path), "/proc/%d/task/%d/children", xtrace_pid, xtrace_pid);

    FILE *f_child = fopen(proc_path, "r");
    if (f_child) {
        int child_pid;
        if (fscanf(f_child, "%d", &child_pid) == 1) {
            fclose(f_child);
            return (pid_t)child_pid;
        }
        fclose(f_child);
    }
    fprintf(stderr, "[ERR] get_ffplay_pid: no ffplay pid!!");
    return xtrace_pid;
}

/**
 * @brief xtraceのPIDから、内部のffplayのPIDを引っこ抜き、そのウィンドウを探索・取得する
 *
 * @param display        X11のディスプレイ構造体
 * @param root           ルートウィンドウ
 * @param xtrace_pid     xtrace（親）プロセスのPID
 * @param pipe_fd        フラッシュ用パイプのファイルディスクリプタ
 * @param buf            mallocされた512KBバッファへのポインタ
 * @param buf_size       バッファの全体サイズ
 * @return Window        発見したffplayのウィンドウ（見つからない場合は None）
 */
Window get_ffplay_window(Display *display, Window root, pid_t xtrace_pid,
                         int pipe_fd, char *buf, size_t buf_size)
{
    wait_and_flush_pipe(pipe_fd, buf, buf_size, 50);
    pid_t ffplay_pid = get_ffplay_pid(xtrace_pid);

    XErrorHandler old_handler = XSetErrorHandler(handle_x11_errors);
    Window ffplay_win = None;

    for (int retry = 0; retry < 150; retry++)
    {
        ffplay_win = find_window_by_pid(display, root, ffplay_pid);
        if (ffplay_win != None) {
            printf("[DEBUG-MAIN] 🎉 Window found on attempt #%d!\n", retry + 1);
            break;
        }
        wait_and_flush_pipe(pipe_fd, buf, buf_size, 20);
    }
    XSetErrorHandler(old_handler);

    return ffplay_win;
}

/**
 * @brief パイプの配線、引数の組み立てを行い、xtrace/ffplayを起動する
 *
 * @param pipe_write_fd パイプの書き込み口 (pipefd[1])
 * @param state         アプリケーションの状態構造体
 * @param filename      再生するファイルのパス
 */
void launch_xtrace_ffplay(int pipe_write_fd, WindowState *state, const char *filename) {
    // 1. 標準出力をパイプに繋ぐ
    dup2(pipe_write_fd, STDOUT_FILENO);
    close(pipe_write_fd);

    // /dev/null を書き込み専用でオープン
    int null_fd = open("/dev/null", O_WRONLY);
    if (null_fd < 0) {
        perror("/dev/null のオープンに失敗しました");
        exit(EXIT_FAILURE);
    }
    // 標準エラー出力 (STDERR_FILENO = 2) を /dev/null にリダイレクト
    if (dup2(null_fd, STDERR_FILENO) < 0) {
        perror("dup2に失敗しました");
        close(null_fd);
        exit(EXIT_FAILURE);
    }
    // 不要になった元のファイルディスクリプタを閉じる
    close(null_fd);

    // 2. 文字列の寿命（スコープ）をこの関数内に閉じ込める
    char *args[32];
    char l_str[16], t_str[16], w_str[16], h_str[16];

    // 3. 引数の組み立て（すでに作られている関数を呼び出す）
    build_ffplay_args(args, state, filename, l_str, t_str, w_str, h_str);

    // 4. 実行（成功すれば戻ってこない）
    execvp("stdbuf", args);
    perror("Execvp stdbuf/xtrace/ffplay failed");
    exit(1);
}

/**
 * @brief パイプ作成、フォーク、子プロセス起動、親の非ブロッキング配線までをワンストップで行う
 *
 * @param pipefd_out  メイン関数側で使うためのパイプfd（配列）を受け取るポインタ
 * @param state       アプリケーションの状態
 * @param filename    再生するファイル名
 * @param xtrace_buf  フラッシュに使う512KBバッファ
 * @param buf_size    バッファのサイズ
 * @return pid_t      生成された子プロセスのPID（エラー時は -1）
 */
pid_t spawn_xtrace_ffplay(int pipefd[2], WindowState *state, const char *filename, char *xtrace_buf, size_t buf_size) {
    // 1. パイプの作成
    if (pipe(pipefd) < 0) {
        perror("Pipe creation failed");
        return -1;
    }

    // パイプ自体の容量を512KBに拡大
    int new_size = fcntl(pipefd[0], F_SETPIPE_SZ, 512 * 1024);
    if (new_size < 0) {
        perror("fcntl F_SETPIPE_SZ failed");
    }

    // 2. フォーク
    pid_t pid = fork();
    if (pid < 0) {
        perror("Fork failed");
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    }

    if (pid == 0) {
        // --- 子プロセス側の宇宙 ---
        close(pipefd[0]); // 読み込み口は使わない

        // 先ほど整理した「起動処理」をここで実行（execvpが成功すれば戻ってこない）
        launch_xtrace_ffplay(pipefd[1], state, filename);
        exit(1);
    }

    // --- 親プロセス側の宇宙 ---
    close(pipefd[1]); // 書き込み口は使わないので即閉じる

    // パイプの出口（親側）を非ブロッキングに設定
    int flags = fcntl(pipefd[0], F_GETFL, 0);
    fcntl(pipefd[0], F_SETFL, flags | O_NONBLOCK);

    // 起動直後の初期フラッシュ（50ms待機）
    wait_and_flush_pipe(pipefd[0], xtrace_buf, buf_size, 50);

    return pid; // メイン関数にPIDを返す
}


int get_fullscreen_status(Display *display, Window win) {
    Atom atom_state = XInternAtom(display, "_NET_WM_STATE", True);
    Atom atom_fullscreen = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", True);
    if (atom_state == None || atom_fullscreen == None) return 0;

    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;
    int is_fs = 0;

    if (XGetWindowProperty(display, win, atom_state, 0, 1024, False, XA_ATOM,
                           &actual_type, &actual_format, &nitems, &bytes_after, &prop) == Success) {
        if (prop) {
            Atom *atoms = (Atom *)prop;
            for (unsigned long i = 0; i < nitems; i++) {
                if (atoms[i] == atom_fullscreen) {
                    is_fs = 1;
                    break;
                }
            }
            XFree(prop);
        }
    }
    return is_fs;
}

int check_always_on_top(Display *display, Window win) {
    Atom atom_state = XInternAtom(display, "_NET_WM_STATE", True);
    Atom atom_above = XInternAtom(display, "_NET_WM_STATE_ABOVE", True);

    if (atom_state == None || atom_above == None) return 0;

    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;
    int is_above = 0;

    if (XGetWindowProperty(display, win, atom_state, 0, 1024, False, AnyPropertyType,
                           &actual_type, &actual_format, &nitems, &bytes_after, &prop) == Success) {
        if (prop) {
            Atom *atoms = (Atom *)prop;
            for (unsigned long k = 0; k < nitems; k++) {
                if (atoms[k] == atom_above) {
                    is_above = 1;
                    break;
                }
            }
            XFree(prop);
        }
    }
    return is_above;
}

void update_window_position(Display *display, Window win, Window root, WindowState *state) {
    Window child_ret;
    int abs_x = 0, abs_y = 0;

    // 1. 映像部分の現在の画面上の絶対座標を取得
    XTranslateCoordinates(display, win, root, 0, 0, &abs_x, &abs_y, &child_ret);

    // 2. ウィンドウマネージャーがくっつけた装飾枠の太さを取得
    Atom frame_extents = XInternAtom(display, "_NET_FRAME_EXTENTS", True);
    int ext_left = 0, ext_top = 0;

    if (frame_extents != None) {
        Atom actual_type; int actual_format;
        unsigned long nitems, bytes_after; unsigned char *prop = NULL;

        if (XGetWindowProperty(display, win, frame_extents, 0, 4, False, XA_CARDINAL,
                               &actual_type, &actual_format, &nitems, &bytes_after, &prop) == Success) {
            if (prop && nitems >= 4) {
                long *extents = (long *)prop;
                ext_left = (int)extents[0];
                ext_top  = (int)extents[2];
            }
            if (prop) XFree(prop);
        }
    }

    // 3. 厚みを正しく引き算して次回用の座標として保存
    state->x = abs_x - ext_left;
    state->y = abs_y - ext_top;
}


// メイン関数へ戻すためのステータス定義
#define PLAYER_NEXT     0  // 次のファイルへ（正常終了、または 'n' が押された）
#define PLAYER_BACK     1  // 前のファイルへ戻る（'b' が押された）
#define PLAYER_EXIT_ALL 2  // プレイヤー全体を即時終了（Escape/'q'/閉じるボタン）

/**
 * @brief X11のイベント登録、キーフック、およびメインの監視ループを実行する
 *
 * @return int 終了ステータス (PLAYER_NEXT, PLAYER_BACK, PLAYER_EXIT_ALL)
 */
int catch_ffplay_events(Display *display, Window ffplay_win, Window root,
                          WindowState *state, pid_t pid, int pipe_read_fd,
                          char *xtrace_buf, size_t buf_size)
{
    // --- 1. X11 イベントの選択とキーの横取り（Grab） ---
    XSelectInput(display, ffplay_win, StructureNotifyMask | PropertyChangeMask);

    KeyCode n_code   = XKeysymToKeycode(display, XStringToKeysym("n"));
    KeyCode esc_code = XKeysymToKeycode(display, XStringToKeysym("Escape"));
    KeyCode q_code   = XKeysymToKeycode(display, XStringToKeysym("q"));
    KeyCode b_code   = XKeysymToKeycode(display, XStringToKeysym("b"));

    XGrabKey(display, n_code,   AnyModifier, ffplay_win, False, GrabModeAsync, GrabModeAsync);
    XGrabKey(display, esc_code, AnyModifier, ffplay_win, False, GrabModeAsync, GrabModeAsync);
    XGrabKey(display, q_code,   AnyModifier, ffplay_win, False, GrabModeAsync, GrabModeAsync);
    XGrabKey(display, b_code,   AnyModifier, ffplay_win, False, GrabModeAsync, GrabModeAsync);

    int go_back_flag = 0;
    int ffplay_running = 1;
    int status;

    // --- 2. メイン監視ループ ---
    while (ffplay_running) {
        // xtrace(ffplay)終了を検知
        if (waitpid(pid, &status, WNOHANG) != 0) {
            ffplay_running = 0;
            break;
        }

        // 512KBバッファを渡して poll 監視（10ms待機を兼ねる）
        if (wait_and_check_pipe_poll_loop(pipe_read_fd, xtrace_buf, buf_size, 10)) {
            printf("\n★【閉じるボタン検知】プレイヤー全体を即時終了します。\n");
            fflush(stdout);
            kill(pid, SIGTERM); waitpid(pid, NULL, 0);
            close(pipe_read_fd);
            return PLAYER_EXIT_ALL; // メイン関数に「全体終了」を伝える
        }

        // X11 イベント処理
        int event_limit = 5;
        while (XPending(display) && event_limit-- > 0) {
            XEvent event;
            XNextEvent(display, &event);

            if (event.type == ConfigureNotify) {
                XConfigureEvent cev = event.xconfigure;
                int current_fs = get_fullscreen_status(display, ffplay_win);
                state->is_fullscreen = current_fs; // ポインタなので -> に変更

                update_window_position(display, ffplay_win, root, state);

                if (!current_fs) {
                    state->width = cev.width;
                    state->height = cev.height;
                }
            }
            else if (event.type == PropertyNotify) {
                state->is_above = check_always_on_top(display, ffplay_win);
            }
            else if (event.type == KeyPress) {
                if (event.xkey.keycode == n_code) {
                    printf("Press n...\n");
                    kill(pid, SIGTERM); waitpid(pid, NULL, 0);
                    ffplay_running = 0;
                    break;
                }
                else if (event.xkey.keycode == b_code) {
                    kill(pid, SIGTERM); waitpid(pid, NULL, 0);
                    go_back_flag = 1;
                    ffplay_running = 0;
                    break;
                }
                else if (event.xkey.keycode == esc_code || event.xkey.keycode == q_code) {
                    kill(pid, SIGTERM); waitpid(pid, NULL, 0);
                    close(pipe_read_fd);
                    return PLAYER_EXIT_ALL; // メイン関数に「全体終了」を伝える
                }
            }
        }
    }

    // --- 3. ループを抜けた後の後始末 ---
    usleep(10000);
    close(pipe_read_fd);

    // 戻るボタンが押されていたかどうかの判定を戻り値にする
    if (go_back_flag) {
        return PLAYER_BACK;
    }
    return PLAYER_NEXT;
}


#define XTRACE_BUF_SIZE (512 * 1024) // 512KB

int main(int argc, char *argv[])
{
    char *dir_path = NULL;
    char *target_file = NULL;
    char **files = NULL;
    Display *display = NULL;
    Window root = 0;
    char *xtrace_buf = NULL;
    int pipefd[2] = {0};

    // xtrace のチェック
    if (!check_command_exists("xtrace")) {
        fprintf(stderr, "エラー: 'xtrace' が見つかりません。プログラムを終了します。\n");
        return EXIT_FAILURE;
    }

    // 1. 引数が1つ以上あるかチェック
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <directory_or_file_path>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // 2. パスの自動判別とディレクトリ移動
    if (resolve_and_chdir(argv[1], &dir_path, &target_file) != 0) {
        goto cleanup_all;
    }

    files = calloc(MAX_FILES, sizeof(char *));
    if (!files) goto cleanup_all;

    int file_count = scan_video_files(files);
    if (file_count <= 0) {
        if (file_count == 0) fprintf(stderr, "No video files found.\n");
        goto cleanup_all;
    }

    // 4. 再生リストのソートと開始インデックス特定
    //qsort(files, file_count, sizeof(char *), compare_versions);
    qsort(files, file_count, sizeof(char *), natural_case_insensitive_compare);
    int start_idx = find_start_index(files, file_count, target_file);

    // 初期値として is_above = 1 (最初から最前面ウィンドウ) を設定
    WindowState state = {100, 100, 640, 480, 0, 1};

    xtrace_buf = (char *)malloc(XTRACE_BUF_SIZE);
    if(xtrace_buf==NULL)goto cleanup_all;

    for (int i = start_idx; i < file_count; i++)
    {
        pid_t pid = spawn_xtrace_ffplay(pipefd, &state, files[i], xtrace_buf, XTRACE_BUF_SIZE);
        if (pid < 0)break;

        if(!display)
        {
            display = XOpenDisplay(NULL);
            if (!display) {
                fprintf(stderr, "Error: Cannot open X display. X11 environment is required.\n");
                goto cleanup_all;
            }
            root = DefaultRootWindow(display);
        }

        Window ffplay_win = get_ffplay_window(display, root, pid,
                                              pipefd[0], xtrace_buf, XTRACE_BUF_SIZE);
        if (ffplay_win == None) {
            fprintf(stderr, "[FATAL] ffplayのウィンドウが見つかりませんでした。終了します。\n");
            kill(pid, SIGTERM);
            close(pipefd[0]);
            waitpid(pid, NULL, 0);
            goto cleanup_all;
        }

        wait_and_flush_pipe(pipefd[0], xtrace_buf, XTRACE_BUF_SIZE, 20);

        int loop_result = catch_ffplay_events(display, ffplay_win, root, &state, pid, pipefd[0], xtrace_buf, XTRACE_BUF_SIZE);

        if (loop_result == PLAYER_EXIT_ALL) {
            goto cleanup_all;
        }
        else if (loop_result == PLAYER_BACK) {
            i -= 2;
            if (i < -1) i = -1;
        }
    }

cleanup_all:
    if (display) XCloseDisplay(display);
    if (files) {
        for (int k = 0; k < MAX_FILES; k++) free(files[k]);
        free(files);
    }
    if(xtrace_buf)free(xtrace_buf);
    free(dir_path);
    free(target_file);
    return 0;
}


