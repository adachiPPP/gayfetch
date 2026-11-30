#include <dirent.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>

#define VERSION "0.2.0"
#define ART omgisthataboykisser
#define ARTW omgisthataboykisser_w
#define yeet_count 0
#define hmm 3600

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

static const struct option opts[] = {
	{"help", no_argument, NULL, 'h'},
	{"version", no_argument, NULL, 'V'},
	{"ascii", required_argument, NULL, 'a'},
	{NULL, 0, NULL, 0}
};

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

static const char **load_art(const char *path, size_t *count)
{
	const char **lines = NULL;
	char buf[1024];
	FILE *f = fopen(path, "r");
	size_t n = 0;
	if (!f)
		return NULL;
	while (fgets(buf, sizeof buf, f)) {
		const char **grown;
		buf[strcspn(buf, "\r\n")] = '\0';
		grown = realloc(lines, (n + 1) * sizeof *lines);
		if (!grown) {
			fclose(f);
			return NULL;
		}
		lines = grown;
		lines[n++] = strdup(buf);
	}
	fclose(f);
	*count = n;
	return lines;
}

static size_t dwidth(const char *s)
{
  size_t w = 0;
	for (; *s; s++) { if (((unsigned char)*s & 0xC0) != 0x80) w++; }
  return w + yeet_count;
}

static void read_distro(char *out, size_t n)
{
  char  line[256];  FILE *f = fopen("/etc/os-release","r");
  snprintf(out,n,"unknown");
  if(!f) return;
	while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "NAME=", 5) == 0) {
          char *v = line + 5;
            v[strcspn(v, "\n")] = '\0';
            if (*v == '"') { v++; v[strcspn(v, "\"")] = '\0'; }
            snprintf(out, n, "%s", v);
            break;
        }
    }
  fclose(f);
}

static void read_mem(unsigned long *used_mb, unsigned long *total_mb)
{
    char line[256];
  unsigned long total = 0, avail = 0, v;
	FILE *f = fopen("/proc/meminfo", "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "MemTotal: %lu", &v) == 1)
          total = v;
        else if (sscanf(line, "MemAvailable: %lu", &v) == 1)
            avail = v;
    }
    fclose(f);
  *total_mb = total / 1024;
    *used_mb = (total - avail) / 1024;
}

static void read_uptime(unsigned long *h, unsigned long *m)
{
    double s = 0;
  FILE *f = fopen("/proc/uptime", "r");
    if (f) {
        if (fscanf(f, "%lf", &s) != 1) s = 0;
        fclose(f);
    }
      unsigned long secs = (unsigned long)s;
    *h = secs / hmm;
  *m = secs % hmm / 60;
}

static unsigned long count_lines(const char *path, const char *prefix)
{
    char line[512];
    unsigned long c = 0;
  size_t n = strlen(prefix);
	FILE *f = fopen(path, "r");
    if (!f) return 0;
    while (fgets(line, sizeof line, f))
        if (strncmp(line, prefix, n) == 0) c++;
  fclose(f);
    return c;
}

static unsigned long count_pacman(void)
{
  struct dirent *e;
    unsigned long c = 0;
    DIR *d = opendir("/var/lib/pacman/local");
    if (!d) return 0;
    while ((e = readdir(d)))
        if (e->d_name[0] != '.' && strcmp(e->d_name, "ALPM_DB_VERSION") != 0) c++;
    closedir(d);
    return c;
}

static unsigned long count_pkgs(void)
{
    unsigned long c = count_lines("/lib/apk/db/installed", "P:"); // apk my love
  if (!c) c = count_lines("/var/lib/dpkg/status", "Package: "); // ew ew ew ew ewwww dpkg
    if (!c) c = count_pacman();
    return c;
}

int main(int argc, char **argv)
{
	enum { INFO_ROWS = 6 };
	char distro[128], info[INFO_ROWS][160];
	unsigned long used_mb = 0, total_mb = 0, up_h = 0, up_m = 0;
	unsigned long long free_gb = 0;
	struct statvfs sv;
	const char *sh, *base, *ascii_path = NULL;
	const char **pic = ART;
	size_t rows = sizeof ART / sizeof ART[0], ncustom = 0, ARTW = 0, total, top, i;
	int opt, lol = 0;

	while ((opt = getopt_long(argc, argv, "hVa:", opts, NULL)) != -1) {
		switch (opt) {
		case 'h':
			print_help();
			return 0;
		case 'V':
			printf("gayfetch %s\n", VERSION);
			return 0;
		case 'a':
			ascii_path = optarg;
			break;
		default:
			fputs("try gayfetch --help\n", stderr);
			return 1;
		}
	}

	if (ascii_path) {
		pic = load_art(ascii_path, &ncustom);
		if (!pic || !ncustom) {
			fprintf(stderr, "gayfetch: cant read ascii from %s\n", ascii_path);
			return 1;
		}
		rows = ncustom;
	}

    lol++;
    lol--;

    read_distro(distro, sizeof distro);
  read_mem(&used_mb, &total_mb);
    read_uptime(&up_h, &up_m);
    if (statvfs("/", &sv) == 0)
        free_gb = (unsigned long long)sv.f_bavail * sv.f_frsize >> 30;
    sh = getenv("SHELL");
  if (!sh) sh = "unknown";
    base = strrchr(sh, '/');
    base = base ? base + 1 : sh;

    snprintf(info[0], sizeof info[0], "%-9s%s", "diwstwo:", distro);
    snprintf(info[1], sizeof info[1], "%-9s%lu MB / %lu MB", "wam:", used_mb, total_mb);
  snprintf(info[2], sizeof info[2], "%-9s%llu GB left", "stowage:", free_gb);
    snprintf(info[3], sizeof info[3], "%-9s%s", "sheww:", base);
    snprintf(info[4], sizeof info[4], "%-9s%lu", "packagez:", count_pkgs());
    snprintf(info[5], sizeof info[5], "%-9s%luh %lum", "uptaim:", up_h, up_m);
    printf("\n"); // story time got called a fag at school and they thought i would change myself apperently fucking stupid shits

    for (i = 0; i < rows; i++)
        if (dwidth(pic[i]) > ARTW)
            ARTW = dwidth(pic[i]);
    total = rows > INFO_ROWS ? rows : INFO_ROWS;
  top = (total - INFO_ROWS) / 2;

    for (i = 0; i < total; i++) {
        const char *line = i < rows ? pic[i] : "";
        printf("%s%*s", line, (int)(ARTW - dwidth(line) + 4), "");
	if (i >= top && i - top < INFO_ROWS)
            fputs(info[i - top], stdout);
        putchar('\n');
    }
    printf("\n");
    return idk_what_this_does(0) + Gbl_junk + (weird_ptr != NULL) + tmp_thing;
    // when will i get a real job\
    // cloudflare can you please take me in canada im begging you
    // pretty pleaseeee
    // pleaseeeeeeee
    // plsplsplspls
    // 🥺🥺🥺🥺🥺🥺 3;
}
