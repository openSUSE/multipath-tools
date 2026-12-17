#ifndef MAIN_H_INCLUDED
#define MAIN_H_INCLUDED

#define MAPGCINT 5

enum daemon_status {
	DAEMON_INIT = 0,
	DAEMON_START,
	DAEMON_CONFIGURE,
	DAEMON_IDLE,
	DAEMON_RUNNING,
	DAEMON_SHUTDOWN,
	DAEMON_STATUS_SIZE,
};

enum remove_path_result {
	REMOVE_PATH_FAILURE = 0x0, /* path could not be removed. It is still
				    * part of the kernel map, but its state
				    * is set to INIT_REMOVED, and it will be
				    * removed at the next possible occasion */
	REMOVE_PATH_SUCCESS = 0x1, /* path was removed */
	REMOVE_PATH_DELAY = 0x2, /* path is set to be removed later. it
			          * currently still exists and is part of the
			          * kernel map */
	REMOVE_PATH_MAP_ERROR = 0x5, /* map was removed because of error. value
				      * includes REMOVE_PATH_SUCCESS bit
				      * because the path was also removed */
};

extern pid_t daemon_pid;
extern int uxsock_timeout;

void exit_daemon(void);
const char *daemon_status(bool *pending_reconfig);
enum daemon_status wait_for_state_change_if(enum daemon_status oldstate,
					    unsigned long ms);
void schedule_reconfigure(enum force_reload_types requested_type);
int need_to_delay_reconfig (struct vectors *);
/*
 * ADD_PATH_LOAD_MAP: put the path into a map. Without it, the path is only
 * added to the multipath structures (merged uevents).
 * ADD_PATH_CHECK_WWID: the path is being re-added because udev reported a
 * different WWID than it had before. If recheck_wwid is set, confirm the
 * WWID with the device before the path is put into a map.
 */
enum add_path_flags {
	ADD_PATH_LOAD_MAP = (1 << 0),
	ADD_PATH_CHECK_WWID = (1 << 1),
};
int ev_add_path(struct path *, struct vectors *, unsigned int);
int ev_remove_path (struct path *, struct vectors *, int);
int ev_add_map (char *, const char *, struct vectors *);
int flush_map(struct multipath *, struct vectors *);

void handle_signals(bool);
int refresh_multipath(struct vectors * vecs, struct multipath * mpp);
int setup_multipath(struct vectors * vecs, struct multipath * mpp);
int update_multipath(struct vectors *vecs, char *mapname);
int reload_and_sync_map(struct multipath *mpp, struct vectors *vecs);

bool handle_path_wwid_change(struct path *pp, struct vectors *vecs);
bool check_path_wwid_change(struct path *pp);
int finish_path_init(struct path *pp, struct vectors * vecs);
int resize_map(struct multipath *mpp, unsigned long long size,
	       struct vectors *vecs);
void set_pr(struct multipath *mpp);
void unset_pr(struct multipath *mpp);
void pr_register_active_paths(struct multipath *mpp,
			      const struct vector_s *registered_paths);
void cleanup_reset_vec(struct vector_s **v);
#endif /* MAIN_H_INCLUDED */
