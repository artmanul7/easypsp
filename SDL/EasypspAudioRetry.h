// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdio>
#if defined(__linux__)
#include <dirent.h>
#include <unistd.h>
#include <cstring>
#endif

struct EasypspAudioRetry {
	unsigned failures = 0;
	double next = 0;
	bool Due(double now) const { return failures && now >= next; }
	bool ShouldLog() const { return failures == 0 || failures == 4 || failures % 12 == 0; }
	void Failed(double now) {
		next = now + (failures < 4 ? 0.25 * (1u << failures) : 5.0);
		++failures;
	}
};

// Some BananaOS kernels omit /proc/asound/card*/pcm*/sub*/status.
// Record only playback holders, never command lines or unrelated fd paths.
inline void EasypspLogPlaybackOwners() {
	bool found = false;
#if defined(__linux__)
	DIR *proc = opendir("/proc");
	if (proc) {
		while (auto *task = readdir(proc)) {
			if (task->d_name[0] < '0' || task->d_name[0] > '9') continue;
			char path[320];
			snprintf(path, sizeof(path), "/proc/%s/fd", task->d_name);
			DIR *fds = opendir(path);
			if (!fds) continue;
			while (auto *fd = readdir(fds)) {
				char link[64];
				ssize_t n = readlinkat(dirfd(fds), fd->d_name, link, sizeof(link) - 1);
				if (n < 14 || link[n-1] != 'p' || strncmp(link, "/dev/snd/pcmC", 13)) continue;
				link[n] = 0;
				snprintf(path, sizeof(path), "/proc/%s/comm", task->d_name);
				char comm[32] = "?";
				if (FILE *f = fopen(path, "r")) {
					if (fgets(comm, sizeof(comm), f)) comm[strcspn(comm, "\n")] = 0;
					fclose(f);
				}
				fprintf(stderr, "EASYPSP_AUDIO busy dev=%s pid=%s name=%s\n", link, task->d_name, comm);
				found = true;
			}
			closedir(fds);
		}
		closedir(proc);
	}
#endif
	if (!found) fprintf(stderr, "EASYPSP_AUDIO playback owner unavailable, retry scheduled\n");
}
