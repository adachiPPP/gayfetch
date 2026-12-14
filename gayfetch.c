#define _POSIX_C_SOURCE 200809L
#if defined(__linux__)
#define _GNU_SOURCE
#endif

#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <glob.h>
#include <pwd.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/types.h>
#include <sys/un.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>

// this file is held together by spite, monster energy and bad decisions
#define VERSION "0.3.0"
#define ART omgisthataboykisser
#define ARTW omgisthataboykisser_w
#define yeet_count 0
#define hmm 3600

/* nerd font glyphs used by the label column */
#define ICON_USER   "\uf007"
#define ICON_HOST   "\U000f01c5"
#define ICON_OSAGE  "\U000f199f"
#define ICON_UPTIME "\U000f0150"
#define ICON_DISTRO "\uf17c"
#define ICON_KERNEL "\uf013"
#define ICON_WM     "\uefc5"
#define ICON_TERM   "\ue795"
#define ICON_SHELL  "\uf489"
#define ICON_CPU    "\U000f035b"
#define ICON_GPU    "\U000f035b"
#define ICON_DISK   "\U000f0249"
#define ICON_MEM    "\uefc5"
#define ICON_COLORS "\u27e8"

#define MAX_ROWS 32
#define VALUE_LEN 512

static const char *omgisthataboykisser[] = {
	"⠀⠀⠀⠀⠀⠀⠀⠀⠀⡔⠠⢤⣄⡀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀",
	"⡴⠒⠒⠒⠒⠒⠶⠦⠄⢹⣄⠀⠀⠑⠄⣀⡠⠤⠴⠒⠒⠒⠀⠀",
	"⢇⠀⠀⠀⠀⠀⠀⠐⠋⠀⠒⠂⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢠⠀",
	"⠈⢆⠀⠀⠀⠀⡤⠤⣄⠀⠀⠀⠀⡤⠤⢄⠀⠀⠀⠀⠀⣠⠃⠀",
	"⠀⡀⠑⢄⡀⡜⠀⡜⠉⡆⠀⠀⠀⡎⠙⡄⠳⡀⢀⣀⣜⠁⠀⠀",
	"⠀⠹⣍⠑⠀⡇⠀⢣⣰⠁⠀⠀⠀⠱⣠⠃⠀⡇⠁⣠⠞⠀⠀⠀",
	"⠀⠀⠀⡇⠔⣦⠀⠀⠀⠈⣉⣀⡀⠀⠀⠰⠶⠖⠘⢧⠀⠀⠀⠀",
	"⠀⠀⠰⠤⠐⠤⣀⡀⠀⠈⠑⣄⡁⠀⡀⣀⠴⠒⠀⠒⠃⠀⠀⠀",
	"⠀⠀⠀⠀⠀⠀⠘⢯⡉⠁⠀⠀⠀⠀⠉⢆⠀⠀⠀⠀⠀⠀⠀⠀",
	"⠀⠀⠀⠀⠀⠀⢀⣞⡄⠀⠀⠀⠀⠀⠀⠈⡆⠀⠀⠀⠀⠀⠀⠀",
};

static int   Gbl_junk = 0;
static char *weird_ptr  =NULL;
static int   tmp_thing;

struct row {
	const char *icon;
	const char *label;
	char value[VALUE_LEN];
};

static struct row rows[MAX_ROWS];
static int row_count;
static int use_color = 1;

static const char *col_label(void) { return use_color ? "\033[1;95m" : ""; }
static const char *col_reset(void) { return use_color ? "\033[0m" : ""; }

static int idk_what_this_does(int x) { int y = x; y += 0; return y; } // someone PLEASE name these i suck at naming

static void print_help(void)
{
    puts("gayfetch " VERSION " - the gayest tiny system info thingy i made out of boredom");
    puts("");
    puts("usage: gayfetch [options]");
    puts("");
    puts("options:");
    puts("  -a, --ascii FILE   use custom ascii art from FILE (one line per row or i will bite you >:3)");
    puts("  -h, --help         show this menu and exit");
    puts("  -V, --version      show version and exit");
    puts("");
    puts("example:");
    puts("  gayfetch --ascii ~/art.txt");
}

// one line per row or i will bite you >:3
static char **load_art(const char *path, size_t *count)
{
	char **lines = NULL;
	char buf[1024];
	FILE *f = fopen(path, "r");
	size_t n = 0;

	if (!f)
		return NULL;

	while (fgets(buf, sizeof buf, f)) {
		char **grown;

		buf[strcspn(buf, "\r\n")] = '\0';
		grown = realloc(lines, (n + 1) * sizeof *lines);
		if (!grown) {
			while (n)
				free(lines[--n]);
			free(lines);
			fclose(f);
			return NULL;
		}
		lines = grown;
		lines[n] = strdup(buf);
		if (!lines[n]) {
			while (n)
				free(lines[--n]);
			free(lines);
			fclose(f);
			return NULL;
		}
		n++;
	}
	fclose(f);
	*count = n;
	return lines;
}

static void add_row(const char *icon, const char *label, const char *fmt, ...)
{
	va_list ap;
	struct row *r;

	if (row_count >= MAX_ROWS)
		return;

	r = &rows[row_count++];
	r->icon = icon;
	r->label = label;

	va_start(ap, fmt);
	vsnprintf(r->value, sizeof r->value, fmt, ap);
	va_end(ap);
}

static void trim(char *s)
{
	char *start = s;
	char *end;

	while (*start && isspace((unsigned char)*start))
		start++;
	if (start != s)
		memmove(s, start, strlen(start) + 1);

	end = s + strlen(s);
	while (end > s && isspace((unsigned char)end[-1]))
		*--end = '\0';
}

static void copy_str(char *dst, size_t n, const char *src)
{
	size_t len;

	if (!n)
		return;
	if (!src)
		src = "unknown";

	len = strlen(src);
	if (len >= n)
		len = n - 1;
	memcpy(dst, src, len);
	dst[len] = '\0';
}

static bool run_cmd(const char *cmd, char *out, size_t outsz)
{
	FILE *fp;
	size_t len;
	int status;

	if (!outsz)
		return false;

	fp = popen(cmd, "r");
	if (!fp)
		return false;

	len = fread(out, 1, outsz - 1, fp);
	out[len] = '\0';
	status = pclose(fp);

	return len > 0 || status == 0;
}

static bool find_version(const char *text, char *out, size_t outsz)
{
	const char *p = text;

	while (*p) {
		if (isdigit((unsigned char)*p)) {
			const char *start = p;
			size_t len;

			while (*p && (isalnum((unsigned char)*p) || *p == '.' ||
				      *p == '-' || *p == '+' || *p == '_'))
				p++;

			len = (size_t)(p - start);
			while (len && (start[len - 1] == '-' || start[len - 1] == '.'))
				len--;

			if (len && len < outsz) {
				memcpy(out, start, len);
				out[len] = '\0';
				return true;
			}
		}
		if (*p)
			p++;
	}

	out[0] = '\0';
	return false;
}

static bool sip_line(const char *path, char *out, size_t n)
{
	FILE *f = fopen(path, "r");

	if (!f)
		return false;
	if (!fgets(out, (int)n, f)) {
		fclose(f);
		return false;
	}
	fclose(f);
	trim(out);
	return true;
}

static bool sip_num(const char *path, int *value)
{
	FILE *f = fopen(path, "r");
	bool ok;

	if (!f)
		return false;
	ok = fscanf(f, "%d", value) == 1;
	fclose(f);
	return ok;
}

static bool grab_json(const char *json, const char *key, char *out, size_t n)
{
	char needle[64];
	const char *p;
	const char *end;
	size_t len;

	snprintf(needle, sizeof needle, "\"%s\"", key);
	p = strstr(json, needle);
	if (!p)
		return false;

	p = strchr(p + strlen(needle), ':');
	if (!p)
		return false;

	p++;
	while (*p == ' ' || *p == '\t')
		p++;
	if (*p == '"')
		p++;

	end = strchr(p, '"');
	if (!end)
		return false;

	len = (size_t)(end - p);
	if (len >= n)
		len = n - 1;
	memcpy(out, p, len);
	out[len] = '\0';
	return true;
}

// hyprland is a diva so we ask its socket directly. no hyprctl babysitting
static bool ask_hyprland(char *out, size_t n)
{
	const char *runtime = getenv("XDG_RUNTIME_DIR");
	const char *sig = getenv("HYPRLAND_INSTANCE_SIGNATURE");
	char path[512];
	char buf[8192];
	struct sockaddr_un addr;
	int fd;
	ssize_t got;
	size_t used = 0;

	if (!runtime || !sig)
		return false;

	snprintf(path, sizeof path, "%s/hypr/%s/.socket.sock", runtime, sig);
	if (strlen(path) >= sizeof addr.sun_path)
		return false;

	fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (fd < 0)
		return false;
	fcntl(fd, F_SETFD, FD_CLOEXEC);

	memset(&addr, 0, sizeof addr);
	addr.sun_family = AF_UNIX;
	memcpy(addr.sun_path, path, strlen(path) + 1);

	if (connect(fd, (struct sockaddr *)&addr, sizeof addr) != 0) {
		close(fd);
		return false;
	}

	if (write(fd, "j/version", 9) != 9) {
		close(fd);
		return false;
	}

	while (used < sizeof buf - 1 &&
	       (got = read(fd, buf + used, sizeof buf - 1 - used)) > 0)
		used += (size_t)got;

	close(fd);
	buf[used] = '\0';

	if (!grab_json(buf, "tag", out, n))
		return grab_json(buf, "version", out, n);

	if (out[0] == 'v')
		memmove(out, out + 1, strlen(out));
	return out[0] != '\0';
}

static bool peek_kitty(char *out, size_t n)
{
	const char *dir = getenv("KITTY_INSTALLATION_DIR");
	char path[512];
	char line[512];
	FILE *f;

	if (dir && *dir)
		snprintf(path, sizeof path, "%s/kitty/constants.py", dir);
	else
		copy_str(path, sizeof path, "/usr/lib/kitty/kitty/constants.py");

	f = fopen(path, "r");
	if (!f)
		return false;

	while (fgets(line, sizeof line, f)) {
		char *p = strstr(line, "version: Version = Version(");

		if (p) {
			int major, minor, patch;

			p += strlen("version: Version = Version(");
			if (sscanf(p, "%d, %d, %d", &major, &minor, &patch) == 3) {
				snprintf(out, n, "%d.%d.%d", major, minor, patch);
				fclose(f);
				return true;
			}
			break;
		}
	}

	fclose(f);
	return false;
}

static bool peek_zsh(char *out, size_t n)
{
	DIR *d = opendir("/usr/share/zsh");
	struct dirent *entry;
	bool found = false;

	if (!d)
		return false;

	while ((entry = readdir(d))) {
		if (isdigit((unsigned char)entry->d_name[0]) &&
		    strchr(entry->d_name, '.')) {
			copy_str(out, n, entry->d_name);
			found = true;
			break;
		}
	}
	closedir(d);
	return found;
}

static void read_user(char *out, size_t n)
{
	struct passwd *pw = getpwuid(getuid());

	if (pw && pw->pw_name)
		copy_str(out, n, pw->pw_name);
	else
		copy_str(out, n, getenv("USER"));
}

static void read_host(char *out, size_t n)
{
	char host[256];
	char *dot;

	if (gethostname(host, sizeof host) != 0) {
		copy_str(out, n, "unknown");
		return;
	}
	host[sizeof host - 1] = '\0';
	dot = strchr(host, '.');
	if (dot)
		*dot = '\0';
	copy_str(out, n, host);
}

static long long file_birth(const char *path)
{
#if defined(__linux__) && defined(STATX_BTIME) && defined(AT_STATX_SYNC_AS_STAT)
	struct statx stx;

	if (statx(AT_FDCWD, path, AT_STATX_SYNC_AS_STAT, STATX_BTIME, &stx) == 0 &&
	    (stx.stx_mask & STATX_BTIME) && stx.stx_btime.tv_sec > 0)
		return (long long)stx.stx_btime.tv_sec;
#endif
	{
		struct stat st;

		if (stat(path, &st) == 0)
			return (long long)st.st_mtime;
	}

	return 0;
}

static void read_os_age(char *out, size_t n)
{
	long long birth = file_birth("/");
	long long now = (long long)time(NULL);
	long long days;

	if (!birth)
		birth = file_birth("/etc/os-release");

	if (!birth) {
		copy_str(out, n, "unknown");
		return;
	}

	days = (now - birth) / 86400;
	if (days < 0)
		days = 0;

	snprintf(out, n, "%lld day%s", days, days == 1 ? "" : "s");
}

static void read_uptime(char *out, size_t n)
{
	double up = 0;
	unsigned long secs, days, hours, mins, seconds;
	FILE *f = fopen("/proc/uptime", "r");

	if (f) {
		if (fscanf(f, "%lf", &up) != 1)
			up = 0;
		fclose(f);
	}

	if (up < 0)
		up = 0;

	secs = (unsigned long)up;
	days = secs / 86400;
	hours = secs % 86400 / hmm;
	mins = secs % hmm / 60;
	seconds = secs % 60;

	if (days)
		snprintf(out, n, "%lu day%s, %lu hour%s", days,
			 days == 1 ? "" : "s", hours, hours == 1 ? "" : "s");
	else if (hours)
		snprintf(out, n, "%lu hour%s, %lu min%s", hours,
			 hours == 1 ? "" : "s", mins, mins == 1 ? "" : "s");
	else if (mins)
		snprintf(out, n, "%lu min%s", mins, mins == 1 ? "" : "s");
	else
		snprintf(out, n, "%lu second%s", seconds, seconds == 1 ? "" : "s");
}

static void read_distro(char *out, size_t n)
{
	char name[128] = "Linux";
	char line[512];
	struct utsname u;
	// apk my love
	// ew ew ew ew ewwww dpkg
	FILE *f = fopen("/etc/os-release", "r");

	if (f) {
		while (fgets(line, sizeof line, f)) {
			if (strncmp(line, "NAME=", 5) == 0) {
				char *v = line + 5;
				v[strcspn(v, "\r\n")] = '\0';
				if (*v == '"' || *v == '\'') {
					char quote = *v++;
					char *end = strrchr(v, quote);
					if (end)
						*end = '\0';
				}
				copy_str(name, sizeof name, v);
				break;
			}
		}
		fclose(f);
	}

	if (uname(&u) == 0)
		snprintf(out, n, "%s %s", name, u.machine);
	else
		copy_str(out, n, name);
}

static void read_kernel(char *out, size_t n)
{
	struct utsname u;

	if (uname(&u) == 0)
		snprintf(out, n, "%s %s", u.sysname, u.release);
	else
		copy_str(out, n, "unknown");
}

static void read_wm(char *out, size_t n)
{
	const char *session = getenv("XDG_SESSION_TYPE");
	const char *suffix = "";
	char buf[8192];
	char version[128] = "";

	if (session && strcmp(session, "wayland") == 0)
		suffix = " (Wayland)";
	else if (session && strcmp(session, "x11") == 0)
		suffix = " (X11)";

	if (getenv("HYPRLAND_INSTANCE_SIGNATURE")) {
		if (!ask_hyprland(version, sizeof version)) {
			if (run_cmd("hyprctl version 2>/dev/null", buf, sizeof buf)) {
				char *tag = strstr(buf, "Tag: ");
				if (tag) {
					char *end;
					tag += 5;
					if (*tag == 'v')
						tag++;
					end = strchr(tag, ',');
					if (end)
						*end = '\0';
					trim(tag);
					copy_str(version, sizeof version, tag);
				}
				if (!version[0]) {
					char *p = strstr(buf, "Hyprland ");
					if (p)
						find_version(p + 9, version, sizeof version);
				}
			}
		}
		if (version[0])
			snprintf(out, n, "Hyprland %s%s", version, suffix);
		else
			snprintf(out, n, "Hyprland%s", suffix);
		return;
	}

	if (getenv("SWAYSOCK")) {
		if (run_cmd("sway --version 2>/dev/null", buf, sizeof buf))
			find_version(buf, version, sizeof version);
		if (version[0])
			snprintf(out, n, "Sway %s%s", version, suffix);
		else
			snprintf(out, n, "Sway%s", suffix);
		return;
	}

	{
		const char *desktop = getenv("XDG_CURRENT_DESKTOP");
		if (desktop && *desktop) {
			char name[128];
			char *colon;
			copy_str(name, sizeof name, desktop);
			colon = strchr(name, ':');
			if (colon)
				*colon = '\0';
			trim(name);
			snprintf(out, n, "%s%s", name, suffix);
			return;
		}
	}

	{
		const char *desktop = getenv("DESKTOP_SESSION");
		if (desktop && *desktop) {
			const char *base = strrchr(desktop, '/');
			base = base ? base + 1 : desktop;
			snprintf(out, n, "%s%s", base, suffix);
			return;
		}
	}

	copy_str(out, n, "unknown");
}

static void read_term(char *out, size_t n)
{
	const char *term_program = getenv("TERM_PROGRAM");
	const char *term_version = getenv("TERM_PROGRAM_VERSION");
	const char *terminal = getenv("TERMINAL");
	const char *term = getenv("TERM");
	char buf[1024];
	char version[128];

	if (getenv("KITTY_WINDOW_ID") || getenv("KITTY_PID") ||
	    (term && strstr(term, "kitty")) ||
	    (terminal && strstr(terminal, "kitty"))) {
		if (peek_kitty(version, sizeof version) ||
		    (run_cmd("kitty --version 2>/dev/null", buf, sizeof buf) &&
		     find_version(buf, version, sizeof version)))
			snprintf(out, n, "kitty %s", version);
		else
			copy_str(out, n, "kitty");
		return;
	}

	if (term_program && *term_program) {
		if (term_version && *term_version)
			snprintf(out, n, "%s %s", term_program, term_version);
		else
			copy_str(out, n, term_program);
		return;
	}

	if ((term && strstr(term, "alacritty")) ||
	    (terminal && strstr(terminal, "alacritty"))) {
		if (run_cmd("alacritty --version 2>/dev/null", buf, sizeof buf) &&
		    find_version(buf, version, sizeof version))
			snprintf(out, n, "alacritty %s", version);
		else
			copy_str(out, n, "alacritty");
		return;
	}

	if ((term && strstr(term, "foot")) ||
	    (terminal && strstr(terminal, "foot"))) {
		if (run_cmd("foot --version 2>/dev/null", buf, sizeof buf) &&
		    find_version(buf, version, sizeof version))
			snprintf(out, n, "foot %s", version);
		else
			copy_str(out, n, "foot");
		return;
	}

	if (term && *term)
		copy_str(out, n, term);
	else
		copy_str(out, n, "unknown");
}

static void read_shell(char *out, size_t n)
{
	const char *shell = getenv("SHELL");
	const char *base;
	char cmd[1024];
	char buf[1024];
	char version[128];

	if (!shell || !*shell) {
		struct passwd *pw = getpwuid(getuid());
		shell = pw && pw->pw_shell ? pw->pw_shell : "/bin/sh";
	}

	base = strrchr(shell, '/');
	base = base ? base + 1 : shell;

	if (strcmp(base, "zsh") == 0 && peek_zsh(version, sizeof version)) {
		snprintf(out, n, "%s %s", base, version);
		return;
	}

	snprintf(cmd, sizeof cmd, "'%s' --version 2>/dev/null", shell);
	if (run_cmd(cmd, buf, sizeof buf) &&
	    find_version(buf, version, sizeof version))
		snprintf(out, n, "%s %s", base, version);
	else
		copy_str(out, n, base);
}

static void read_cpu(char *out, size_t n)
{
	char line[512];
	FILE *f = fopen("/proc/cpuinfo", "r");

	copy_str(out, n, "unknown");
	if (!f)
		return;

	while (fgets(line, sizeof line, f)) {
		if (strncmp(line, "model name", 10) == 0) {
			char *value = strchr(line, ':');
			if (value) {
				trim(value + 1);
				copy_str(out, n, value + 1);
			}
			break;
		}
	}
	fclose(f);
}

static void read_mem(char *out, size_t n)
{
	unsigned long total_kb = 0, available_kb = 0;
	unsigned long free_kb = 0, buffers_kb = 0, cached_kb = 0;
	char line[256];
	FILE *f = fopen("/proc/meminfo", "r");

	if (!f) {
		copy_str(out, n, "unknown");
		return;
	}

	while (fgets(line, sizeof line, f)) {
		unsigned long value;
		if (sscanf(line, "MemTotal: %lu", &value) == 1)
			total_kb = value;
		else if (sscanf(line, "MemAvailable: %lu", &value) == 1)
			available_kb = value;
		else if (sscanf(line, "MemFree: %lu", &value) == 1)
			free_kb = value;
		else if (sscanf(line, "Buffers: %lu", &value) == 1)
			buffers_kb = value;
		else if (sscanf(line, "Cached: %lu", &value) == 1)
			cached_kb = value;
	}
	fclose(f);

	if (!total_kb) {
		copy_str(out, n, "unknown");
		return;
	}
	if (!available_kb)
		available_kb = free_kb + buffers_kb + cached_kb;

	{
		double total_gib = total_kb / 1048576.0;
		double used_gib = (total_kb - available_kb) / 1048576.0;
		int percent = (int)(used_gib / total_gib * 100.0 + 0.5);

		snprintf(out, n, "%.2f GiB / %.2f GiB (%d%%)",
			 used_gib, total_gib, percent);
	}
}

static void read_disk(char *out, size_t n)
{
	struct statvfs vfs;
	char line[1024];
	char fs[64] = "unknown";
	FILE *mounts;

	if (statvfs("/", &vfs) != 0) {
		copy_str(out, n, "unknown");
		return;
	}

	mounts = fopen("/proc/mounts", "r");
	if (mounts) {
		while (fgets(line, sizeof line, mounts)) {
			char device[256], mountpoint[256], type[64];
			if (sscanf(line, "%255s %255s %63s", device, mountpoint, type) == 3 &&
			    strcmp(mountpoint, "/") == 0) {
				copy_str(fs, sizeof fs, type);
				break;
			}
		}
		fclose(mounts);
	}

	{
		unsigned long long total = (unsigned long long)vfs.f_blocks * vfs.f_frsize;
		unsigned long long free_bytes = (unsigned long long)vfs.f_bfree * vfs.f_frsize;
		unsigned long long used = total > free_bytes ? total - free_bytes : 0;
		double total_gib = total / 1073741824.0;
		double used_gib = used / 1073741824.0;
		int percent = total ? (int)(used * 100.0 / total + 0.5) : 0;

		snprintf(out, n, "%.2f GiB / %.2f GiB (%d%%) - %s",
			 used_gib, total_gib, percent, fs);
	}
}

static bool read_pci_id(const char *path, char *out, size_t n)
{
	char line[64];
	unsigned int id;

	if (!sip_line(path, line, sizeof line))
		return false;
	if (sscanf(line, "0x%x", &id) != 1 && sscanf(line, "%x", &id) != 1)
		return false;

	snprintf(out, n, "%04x", id);
	return true;
}

static bool pci_lookup(const char *vendor, const char *device, char *out, size_t n)
{
	static const char *const paths[] = {
		"/usr/share/hwdata/pci.ids",
		"/usr/share/misc/pci.ids",
		"/usr/share/pci.ids",
	};
	char line[512];
	size_t i;

	for (i = 0; i < sizeof paths / sizeof paths[0]; i++) {
		FILE *f = fopen(paths[i], "r");
		bool in_vendor = false;

		if (!f)
			continue;

		while (fgets(line, sizeof line, f)) {
			if (!in_vendor) {
				if (line[0] == '\t' || line[0] == '#' || line[0] == '\n')
					continue;
				if (strncmp(line, vendor, 4) == 0 &&
				    isspace((unsigned char)line[4]))
					in_vendor = true;
			} else {
				if (line[0] == '#' || line[0] == '\n')
					continue;
				if (line[0] != '\t')
					break;
				if (strncmp(line + 1, device, 4) == 0 &&
				    isspace((unsigned char)line[5])) {
					char *name = line + 5;
					while (*name == ' ' || *name == '\t')
						name++;
					copy_str(out, n, name);
					trim(out);
					fclose(f);
					return true;
				}
			}
		}
		fclose(f);
	}

	return false;
}

static const char *who_made_gpu(const char *vendor)
{
	if (strcmp(vendor, "10de") == 0)
		return "NVIDIA";
	if (strcmp(vendor, "8086") == 0)
		return "Intel";
	if (strcmp(vendor, "1002") == 0)
		return "AMD";
	return "GPU";
}

static bool nvidia_name(const char *slot, char *out, size_t n)
{
	char path[256];
	char line[256];
	FILE *f;

	if (!slot[0])
		return false;

	snprintf(path, sizeof path,
		 "/proc/driver/nvidia/gpus/%s/information", slot);
	f = fopen(path, "r");
	if (!f)
		return false;

	while (fgets(line, sizeof line, f)) {
		if (strncmp(line, "Model:", 6) == 0) {
			char *name = line + 6;
			trim(name);
			copy_str(out, n, name);
			fclose(f);
			return true;
		}
	}

	fclose(f);
	return false;
}

static bool pci_slot(const char *card, char *out, size_t n)
{
	char path[512];
	char line[256];
	FILE *f;

	snprintf(path, sizeof path, "%s/device/uevent", card);
	f = fopen(path, "r");
	if (!f)
		return false;

	while (fgets(line, sizeof line, f)) {
		if (strncmp(line, "PCI_SLOT_NAME=", 14) == 0) {
			char *slot = line + 14;
			trim(slot);
			copy_str(out, n, slot);
			fclose(f);
			return true;
		}
	}

	fclose(f);
	return false;
}

static int gpu_clock(const char *card)
{
	char path[512];
	int freq = 0;
	int value;

	snprintf(path, sizeof path, "%s/gt_max_freq_mhz", card);
	if (sip_num(path, &value) && value > freq)
		freq = value;

	snprintf(path, sizeof path, "%s/gt_boost_freq_mhz", card);
	if (sip_num(path, &value) && value > freq)
		freq = value;

	return freq;
}

static void pretty_gpu(const char *brand, const char *device, char *out, size_t n)
{
	char model[200];
	const char *left = strchr(device, '[');
	const char *right = left ? strchr(left, ']') : NULL;

	if (left && right && right > left + 1) {
		size_t len = (size_t)(right - left - 1);
		if (len >= sizeof model)
			len = sizeof model - 1;
		memcpy(model, left + 1, len);
		model[len] = '\0';
	} else {
		copy_str(model, sizeof model, device);
	}
	trim(model);

	if (strncmp(model, brand, strlen(brand)) == 0)
		snprintf(out, n, "%s", model);
	else
		snprintf(out, n, "%s %s", brand, model);
}

static bool is_it_igpu(const char *brand, const char *name)
{
	if (strcmp(brand, "Intel") == 0)
		return true;
	if (strcmp(brand, "AMD") == 0)
		return !strstr(name, "RX ") && !strstr(name, "Radeon Pro");
	return false;
}

static void add_gpu(const char *name, int freq, bool integrated)
{
	char clocks[64] = "";
	char value[VALUE_LEN];

	if (freq > 0) {
		if (freq >= 1000)
			snprintf(clocks, sizeof clocks, " @ %.2f GHz", freq / 1000.0);
		else
			snprintf(clocks, sizeof clocks, " @ %d MHz", freq);
	}

	snprintf(value, sizeof value, "%.200s%s [%s]", name, clocks,
		 integrated ? "Integrated" : "Discrete");
	add_row(ICON_GPU, "gpuwu", "%s", value);
}

static bool is_a_card(const char *path)
{
	const char *name = strrchr(path, '/');
	const char *p;

	if (!name)
		return false;
	name++;

	if (strncmp(name, "card", 4) != 0)
		return false;
	for (p = name + 4; *p; p++) {
		if (!isdigit((unsigned char)*p))
			return false;
	}
	return *p == '\0' && p != name + 4;
}

// no nvidia-smi and no lspci. they are slow and i have places to be
static void read_gpus(void)
{
	struct {
		char name[256];
		int freq;
		bool integrated;
	} gpus[8];
	int gpu_count = 0;
	glob_t cards;
	size_t i;
	int pass;

	if (glob("/sys/class/drm/card*", 0, NULL, &cards) == 0) {
		for (i = 0; i < cards.gl_pathc && gpu_count < 8; i++) {
			const char *card = cards.gl_pathv[i];
			char path[512];
			char vendor_id[16];
			char device_id[16];
			char slot[64] = "";
			char device_name[256];
			const char *brand;
			bool integrated;
			int freq;

			if (!is_a_card(card))
				continue;

			snprintf(path, sizeof path, "%s/device/vendor", card);
			if (!read_pci_id(path, vendor_id, sizeof vendor_id))
				continue;
			snprintf(path, sizeof path, "%s/device/device", card);
			if (!read_pci_id(path, device_id, sizeof device_id))
				continue;

			pci_slot(card, slot, sizeof slot);
			brand = who_made_gpu(vendor_id);

			if (strcmp(brand, "NVIDIA") == 0 &&
			    nvidia_name(slot, device_name, sizeof device_name)) {
				/* /proc already gives the marketing name. */
			} else if (pci_lookup(vendor_id, device_id, device_name,
					      sizeof device_name)) {
				char full_name[256];
				pretty_gpu(brand, device_name, full_name, sizeof full_name);
				copy_str(device_name, sizeof device_name, full_name);
			} else {
				snprintf(device_name, sizeof device_name, "%s GPU", brand);
			}

			integrated = is_it_igpu(brand, device_name);
			freq = gpu_clock(card);

			copy_str(gpus[gpu_count].name, sizeof gpus[gpu_count].name,
				 device_name);
			gpus[gpu_count].freq = freq;
			gpus[gpu_count].integrated = integrated;
			gpu_count++;
		}
		globfree(&cards);
	}

	for (pass = 0; pass < 2; pass++) {
		for (i = 0; i < (size_t)gpu_count; i++) {
			if (gpus[i].integrated == (pass == 1))
				add_gpu(gpus[i].name, gpus[i].freq,
					      gpus[i].integrated);
		}
	}

	if (gpu_count == 0)
		add_row(ICON_GPU, "gpu", "unknown");
}

static size_t dwidth(const char *s)
{
  size_t w = 0;
	for (; *s; s++) { if (((unsigned char)*s & 0xC0) != 0x80) w++; }
  return w + yeet_count;
}

static void paint_dots(char *out, size_t n)
{
	static const int colors[] = {90, 91, 92, 93, 94, 95, 96, 97};
	size_t used = 0;
	size_t i;

	if (!n)
		return;
	out[0] = '\0';

	for (i = 0; i < sizeof colors / sizeof colors[0]; i++) {
		int wrote;

		if (use_color)
			wrote = snprintf(out + used, n - used,
					 "%s\033[%dm\u25cf\033[0m",
					 i ? " " : "", colors[i]);
		else
			wrote = snprintf(out + used, n - used, "%s\u25cf",
					 i ? " " : "");

		if (wrote < 0)
			break;
		if ((size_t)wrote >= n - used) {
			used = n - 1;
			break;
		}
		used += (size_t)wrote;
	}
}

static void print_one(const struct row *r)
{
	const char *label = col_label();
	const char *reset = col_reset();

	printf("%s%s%s %s%-10s%s %s",
	       label, r->icon, reset, label, r->label, reset, r->value);
}

static void print_fetch(const char *const *pic, size_t pic_count)
{
	size_t ARTW = 0;
	size_t info_top = 0;
	size_t total;
	size_t i;

	for (i = 0; i < pic_count; i++) {
		size_t width = dwidth(pic[i]);
		if (width > ARTW)
			ARTW = width;
	}

	total = pic_count > (size_t)row_count ? pic_count : (size_t)row_count;
	info_top = (total - (size_t)row_count) / 2;

	for (i = 0; i < total; i++) {
		const char *line = i < pic_count ? pic[i] : "";
		size_t width = dwidth(line);

		printf("%s%*s", line, (int)(ARTW - width + 4), "");
		if (i >= info_top && i - info_top < (size_t)row_count)
			print_one(&rows[i - info_top]);
		putchar('\n');
	}
}

int main(int argc, char **argv)
{
	char value[VALUE_LEN];
	char dots[VALUE_LEN];
	const char *ascii_path = NULL;
	const char *const *pic = (const char *const *)ART;
	char **custom_art = NULL;
	size_t art_count = sizeof ART / sizeof ART[0];
	int i, lol = 0;

	// no getopt_long here. posix or bust
	for (i = 1; i < argc; i++) {
		const char *arg = argv[i];

		if (strcmp(arg, "--") == 0)
			break;

		if (arg[0] == '-' && arg[1] == '-') {
			if (strcmp(arg, "--help") == 0) {
				print_help();
				return 0;
			}
			if (strcmp(arg, "--version") == 0) {
				printf("gayfetch %s\n", VERSION);
				return 0;
			}
			if (strcmp(arg, "--ascii") == 0) {
				if (++i >= argc) {
					fputs("gayfetch: --ascii needs a file\n", stderr);
					return 1;
				}
				ascii_path = argv[i];
				continue;
			}
			if (strncmp(arg, "--ascii=", 8) == 0) {
				ascii_path = arg + 8;
				continue;
			}
			fputs("try gayfetch --help\n", stderr);
			return 1;
		}

		if (arg[0] == '-' && arg[1] != '\0') {
			size_t j;

			for (j = 1; arg[j]; j++) {
				if (arg[j] == 'h') {
					print_help();
					return 0;
				}
				if (arg[j] == 'V') {
					printf("gayfetch %s\n", VERSION);
					return 0;
				}
				if (arg[j] == 'a') {
					if (arg[j + 1])
						ascii_path = arg + j + 1;
					else if (++i < argc)
						ascii_path = argv[i];
					else {
						fputs("gayfetch: -a needs a file\n", stderr);
						return 1;
					}
					break;
				}
				fputs("try gayfetch --help\n", stderr);
				return 1;
			}
		}
	}

	if (ascii_path) {
		custom_art = load_art(ascii_path, &art_count);
		if (!custom_art || !art_count) {
			fprintf(stderr, "gayfetch: cant read ascii from %s\n", ascii_path);
			return 1;
		}
		pic = (const char *const *)custom_art;
	}

    lol++;
    lol--;

	use_color = getenv("NO_COLOR") == NULL;
	if (getenv("TERM") && strcmp(getenv("TERM"), "dumb") == 0)
		use_color = 0;

	read_user(value, sizeof value);
	add_row(ICON_USER, "usew", "%s", value);

	read_host(value, sizeof value);
	add_row(ICON_HOST, "hostnaim", "%s", value);

	read_os_age(value, sizeof value);
	add_row(ICON_OSAGE, "ows awge", "%s", value);

	read_uptime(value, sizeof value);
	add_row(ICON_UPTIME, "uptaim", "%s", value);

	read_distro(value, sizeof value);
	add_row(ICON_DISTRO, "distwo", "%s", value);

	read_kernel(value, sizeof value);
	add_row(ICON_KERNEL, "kewnew", "%s", value);

	read_wm(value, sizeof value);
	add_row(ICON_WM, "windowwm", "%s", value);

	read_term(value, sizeof value);
	add_row(ICON_TERM, "tewwminal", "%s", value);

	read_shell(value, sizeof value);
	add_row(ICON_SHELL, "sheww", "%s", value);

	read_cpu(value, sizeof value);
	add_row(ICON_CPU, "cpuwu", "%s", value);

	read_gpus();

	read_disk(value, sizeof value);
	add_row(ICON_DISK, "diwsk", "%s", value);

	read_mem(value, sizeof value);
	add_row(ICON_MEM, "mewowy", "%s", value);

	paint_dots(dots, sizeof dots);
	add_row(ICON_COLORS, "cowors", "%s", dots);

    printf("\n"); // story time got called a fag at school and they thought i would change myself apperently fucking stupid shits

	print_fetch(pic, art_count);

	if (custom_art) {
		size_t i;
		for (i = 0; i < art_count; i++)
			free(custom_art[i]);
		free(custom_art);
	}

    printf("\n");
    return idk_what_this_does(0) + Gbl_junk + (weird_ptr != NULL) + tmp_thing + lol;
    /* when will i get a real job\ */
    // cloudflare can you please take me in canada im begging you
    // pretty pleaseeee
    // pleaseeeeeeee
    // plsplsplspls
    // 🥺🥺🥺🥺🥺🥺 3;
}
