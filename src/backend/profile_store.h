/**
 * @file profile_store.h
 * @brief Atomic JSON persistence for SoundDeck priority order and scene profiles.
 *
 * [WHY]
 * Uses temp-file + fsync + rename() so sudden crashes or power loss never
 * corrupt ~/.config/sounddeck/profiles.json.
 */
#ifndef SOUNDDECK_BACKEND_PROFILE_STORE_H
#define SOUNDDECK_BACKEND_PROFILE_STORE_H

#include <stddef.h>
#include "models.h"

bool sd_profile_default_path(char *out_path, size_t cap);
void sd_profile_config_init(SdProfileConfig *cfg);
bool sd_profile_load(const char *path, SdProfileConfig *out_cfg);
bool sd_profile_save(const char *path, const SdProfileConfig *cfg);

#endif /* SOUNDDECK_BACKEND_PROFILE_STORE_H */
