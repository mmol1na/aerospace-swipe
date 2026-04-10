#ifndef CONFIG_H
#define CONFIG_H

#include <CoreFoundation/CoreFoundation.h>

#include "yyjson.h"
#include <errno.h>
#include <pwd.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define CONFIG_PATH_SIZE 1024

typedef struct {
	bool natural_swipe;
	bool wrap_around;
	bool haptic;
	bool skip_empty;
	bool show_menu_bar;
	int fingers;
	int swipe_tolerance;
	int sensitivity; // 1=Low, 2=Medium, 3=High
	float distance_pct;
	float velocity_pct;
	float settle_factor;
	float min_step;
	float min_travel;
	float min_step_fast;
	float min_travel_fast;
	float palm_disp;
	CFTimeInterval palm_age;
	float palm_velocity;
	float fast_distance_factor;
	float fast_velocity_threshold;
	const char* swipe_left;
	const char* swipe_right;
} Config;

static void config_sync_swipe_directions(Config* config)
{
	config->swipe_left = config->natural_swipe ? "next" : "prev";
	config->swipe_right = config->natural_swipe ? "prev" : "next";
}

static void apply_sensitivity(Config* config, int level)
{
	if (level < 1)
		level = 1;
	if (level > 3)
		level = 3;

	config->sensitivity = level;

	switch (level) {
		case 1:
			config->swipe_tolerance = 1;
			config->distance_pct = 0.18f;
			config->velocity_pct = 0.10f;
			config->settle_factor = 0.25f;
			config->min_step = 0.0050f;
			config->min_travel = 0.030f;
			config->min_step_fast = 0.0015f;
			config->min_travel_fast = 0.010f;
			config->fast_distance_factor = 0.60f;
			config->fast_velocity_threshold = 0.28f;
			break;
		case 2:
			config->swipe_tolerance = 2;
			config->distance_pct = 0.10f;
			config->velocity_pct = 0.08f;
			config->settle_factor = 0.25f;
			config->min_step = 0.0035f;
			config->min_travel = 0.018f;
			config->min_step_fast = 0.0010f;
			config->min_travel_fast = 0.006f;
			config->fast_distance_factor = 0.60f;
			config->fast_velocity_threshold = 0.22f;
			break;
		case 3:
		default:
			config->swipe_tolerance = 2;
			config->distance_pct = 0.06f;
			config->velocity_pct = 0.06f;
			config->settle_factor = 0.25f;
			config->min_step = 0.0025f;
			config->min_travel = 0.010f;
			config->min_step_fast = 0.0f;
			config->min_travel_fast = 0.002f;
			config->fast_distance_factor = 0.60f;
			config->fast_velocity_threshold = 0.16f;
			break;
	}
}

static Config default_config(void)
{
	Config config;
	config.natural_swipe = false;
	config.wrap_around = true;
	config.haptic = false;
	config.skip_empty = true;
	config.show_menu_bar = true;
	config.fingers = 3;
	config.swipe_tolerance = 2;
	config.sensitivity = 2;
	config.distance_pct = 0.10f;
	config.velocity_pct = 0.08f;
	config.settle_factor = 0.25f;
	config.min_step = 0.0035f;
	config.min_travel = 0.018f;
	config.min_step_fast = 0.0010f;
	config.min_travel_fast = 0.006f;
	config.palm_disp = 0.025f;
	config.palm_age = 0.06;
	config.palm_velocity = 0.1f;
	config.fast_distance_factor = 0.60f;
	config.fast_velocity_threshold = 0.22f;
	config.swipe_left = "prev";
	config.swipe_right = "next";

	apply_sensitivity(&config, config.sensitivity);
	config_sync_swipe_directions(&config);
	return config;
}

static bool read_file_to_buffer(const char* path, char** out, size_t* size)
{
	FILE* file = fopen(path, "rb");
	if (!file)
		return false;

	struct stat st;
	if (stat(path, &st) != 0) {
		fclose(file);
		return false;
	}

	*size = (size_t)st.st_size;
	*out = (char*)malloc(*size + 1);
	if (!*out) {
		fclose(file);
		return false;
	}

	size_t nread = fread(*out, 1, *size, file);
	fclose(file);
	if (nread != *size) {
		free(*out);
		*out = NULL;
		return false;
	}

	(*out)[*size] = '\0';
	return true;
}

static bool config_get_home_path(char* buffer, size_t size)
{
	struct passwd* pw = getpwuid(getuid());
	if (!pw)
		return false;

	int written = snprintf(buffer, size, "%s/.config/aerospace-swipe/config.json", pw->pw_dir);
	return written > 0 && (size_t)written < size;
}

static bool config_ensure_home_dirs(void)
{
	struct passwd* pw = getpwuid(getuid());
	if (!pw)
		return false;

	char config_dir[CONFIG_PATH_SIZE];
	char app_dir[CONFIG_PATH_SIZE];

	int config_written = snprintf(config_dir, sizeof(config_dir), "%s/.config", pw->pw_dir);
	int app_written = snprintf(app_dir, sizeof(app_dir), "%s/.config/aerospace-swipe", pw->pw_dir);
	if (config_written <= 0 || app_written <= 0
		|| (size_t)config_written >= sizeof(config_dir)
		|| (size_t)app_written >= sizeof(app_dir))
		return false;

	struct stat st;
	if (stat(config_dir, &st) != 0) {
		if (mkdir(config_dir, 0700) != 0 && errno != EEXIST)
			return false;
	} else if (!S_ISDIR(st.st_mode)) {
		return false;
	}

	if (stat(app_dir, &st) != 0) {
		if (mkdir(app_dir, 0700) != 0 && errno != EEXIST)
			return false;
	} else if (!S_ISDIR(st.st_mode)) {
		return false;
	}

	return true;
}

static void config_apply_doc(Config* config, yyjson_val* root)
{
	yyjson_val* item;
	bool has_sensitivity = false;
	int sensitivity = config->sensitivity;

	item = yyjson_obj_get(root, "natural_swipe");
	if (item && yyjson_is_bool(item))
		config->natural_swipe = yyjson_get_bool(item);

	item = yyjson_obj_get(root, "wrap_around");
	if (item && yyjson_is_bool(item))
		config->wrap_around = yyjson_get_bool(item);

	item = yyjson_obj_get(root, "haptic");
	if (item && yyjson_is_bool(item))
		config->haptic = yyjson_get_bool(item);

	item = yyjson_obj_get(root, "skip_empty");
	if (item && yyjson_is_bool(item))
		config->skip_empty = yyjson_get_bool(item);

	item = yyjson_obj_get(root, "show_menu_bar");
	if (item && yyjson_is_bool(item))
		config->show_menu_bar = yyjson_get_bool(item);

	item = yyjson_obj_get(root, "fingers");
	if (item && yyjson_is_int(item))
		config->fingers = (int)yyjson_get_int(item);

	item = yyjson_obj_get(root, "swipe_tolerance");
	if (item && yyjson_is_int(item))
		config->swipe_tolerance = (int)yyjson_get_int(item);

	item = yyjson_obj_get(root, "sensitivity");
	if (item && yyjson_is_int(item)) {
		has_sensitivity = true;
		sensitivity = (int)yyjson_get_int(item);
	}

	item = yyjson_obj_get(root, "distance_pct");
	if (item && yyjson_is_num(item))
		config->distance_pct = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "velocity_pct");
	if (item && yyjson_is_num(item))
		config->velocity_pct = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "settle_factor");
	if (item && yyjson_is_num(item))
		config->settle_factor = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "min_step");
	if (item && yyjson_is_num(item))
		config->min_step = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "min_travel");
	if (item && yyjson_is_num(item))
		config->min_travel = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "min_step_fast");
	if (item && yyjson_is_num(item))
		config->min_step_fast = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "min_travel_fast");
	if (item && yyjson_is_num(item))
		config->min_travel_fast = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "palm_disp");
	if (item && yyjson_is_num(item))
		config->palm_disp = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "palm_age");
	if (item && yyjson_is_num(item))
		config->palm_age = (CFTimeInterval)yyjson_get_num(item);

	item = yyjson_obj_get(root, "palm_velocity");
	if (item && yyjson_is_num(item))
		config->palm_velocity = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "fast_distance_factor");
	if (item && yyjson_is_num(item))
		config->fast_distance_factor = (float)yyjson_get_num(item);

	item = yyjson_obj_get(root, "fast_velocity_threshold");
	if (item && yyjson_is_num(item))
		config->fast_velocity_threshold = (float)yyjson_get_num(item);

	if (has_sensitivity)
		apply_sensitivity(config, sensitivity);

	config_sync_swipe_directions(config);
}

static bool config_overlay_from_path(Config* config, const char* path)
{
	char* buffer = NULL;
	size_t buffer_size = 0;
	if (!path || !path[0] || !read_file_to_buffer(path, &buffer, &buffer_size))
		return false;

	yyjson_doc* doc = yyjson_read(buffer, buffer_size, 0);
	free(buffer);
	if (!doc) {
		fprintf(stderr, "Failed to parse config JSON at %s. Ignoring file.\n", path);
		return false;
	}

	yyjson_val* root = yyjson_doc_get_root(doc);
	if (!root || !yyjson_is_obj(root)) {
		fprintf(stderr, "Config root at %s is not a JSON object. Ignoring file.\n", path);
		yyjson_doc_free(doc);
		return false;
	}

	config_apply_doc(config, root);
	yyjson_doc_free(doc);
	printf("Loaded config from: %s\n", path);
	return true;
}

static Config load_config(void)
{
	Config config = default_config();
	bool loaded_any = false;

	const char* env_path = getenv("AEROSPACE_SWIPE_CONFIG");
	if (env_path && env_path[0])
		loaded_any |= config_overlay_from_path(&config, env_path);

	loaded_any |= config_overlay_from_path(&config, "./config.json");

	char home_path[CONFIG_PATH_SIZE];
	if (config_get_home_path(home_path, sizeof(home_path)))
		loaded_any |= config_overlay_from_path(&config, home_path);

	if (!loaded_any)
		fprintf(stderr, "Using default configuration.\n");

	return config;
}

static bool save_config(const Config* config)
{
	if (!config_ensure_home_dirs()) {
		fprintf(stderr, "Failed to create config directory.\n");
		return false;
	}

	char path[CONFIG_PATH_SIZE];
	if (!config_get_home_path(path, sizeof(path))) {
		fprintf(stderr, "Failed to resolve config path.\n");
		return false;
	}

	yyjson_mut_doc* doc = yyjson_mut_doc_new(NULL);
	yyjson_mut_val* root = yyjson_mut_obj(doc);
	yyjson_mut_doc_set_root(doc, root);

	yyjson_mut_obj_add_bool(doc, root, "haptic", config->haptic);
	yyjson_mut_obj_add_bool(doc, root, "natural_swipe", config->natural_swipe);
	yyjson_mut_obj_add_bool(doc, root, "wrap_around", config->wrap_around);
	yyjson_mut_obj_add_bool(doc, root, "skip_empty", config->skip_empty);
	yyjson_mut_obj_add_bool(doc, root, "show_menu_bar", config->show_menu_bar);
	yyjson_mut_obj_add_int(doc, root, "fingers", config->fingers);
	yyjson_mut_obj_add_int(doc, root, "sensitivity", config->sensitivity);
	yyjson_mut_obj_add_int(doc, root, "swipe_tolerance", config->swipe_tolerance);
	yyjson_mut_obj_add_real(doc, root, "distance_pct", config->distance_pct);
	yyjson_mut_obj_add_real(doc, root, "velocity_pct", config->velocity_pct);
	yyjson_mut_obj_add_real(doc, root, "settle_factor", config->settle_factor);
	yyjson_mut_obj_add_real(doc, root, "min_step", config->min_step);
	yyjson_mut_obj_add_real(doc, root, "min_travel", config->min_travel);
	yyjson_mut_obj_add_real(doc, root, "min_step_fast", config->min_step_fast);
	yyjson_mut_obj_add_real(doc, root, "min_travel_fast", config->min_travel_fast);
	yyjson_mut_obj_add_real(doc, root, "palm_disp", config->palm_disp);
	yyjson_mut_obj_add_real(doc, root, "palm_age", (double)config->palm_age);
	yyjson_mut_obj_add_real(doc, root, "palm_velocity", config->palm_velocity);
	yyjson_mut_obj_add_real(doc, root, "fast_distance_factor", config->fast_distance_factor);
	yyjson_mut_obj_add_real(doc, root, "fast_velocity_threshold", config->fast_velocity_threshold);

	yyjson_write_err err;
	memset(&err, 0, sizeof(err));
	bool ok = yyjson_mut_write_file(path, doc,
		YYJSON_WRITE_PRETTY_TWO_SPACES | YYJSON_WRITE_NEWLINE_AT_END,
		NULL, &err);
	yyjson_mut_doc_free(doc);

	if (!ok) {
		fprintf(stderr, "Failed to write config to %s: %s\n", path,
			err.msg ? err.msg : "unknown error");
		return false;
	}

	return true;
}

#endif
