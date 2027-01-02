/* The Ark component is a separately versioned ChupathingyCE executable.
 * Game files and writable state live under its own root. Never search PATH
 * or take a binary, mode or command line from a map or server. */
static int ark_file_matches(const char *path, const char *expected)
{
	struct playlist_sha256 hash;
	unsigned char bytes[16384], digest[32];
	char hex[65];
	SDL_IOStream *stream = SDL_IOFromFile(path, "rb");
	Sint64 left = stream ? SDL_GetIOSize(stream) : -1;
	int index;
	if (!stream)
		return 0;
	playlist_sha256_begin(&hash);
	if (left <= 0 || left > 256 * 1024 * 1024)
		left = -1;
	while (left > 0)
	{
		size_t count = left > (Sint64)sizeof(bytes) ? sizeof(bytes) : (size_t)left;
		if (SDL_ReadIO(stream, bytes, count) != count)
			break;
		playlist_sha256_add(&hash, bytes, count);
		left -= count;
	}
	SDL_CloseIO(stream);
	if (left)
		return 0;
	playlist_sha256_end(&hash, digest);
	for (index = 0; index < 32; ++index)
		snprintf(hex + 2 * index, 3, "%02x", digest[index]);
	return !strcmp(hex, expected);
}

/* Discovery and launch use the same pinned files. No user paths or game
 * assets are returned to the editor. Never hash on menu refresh. */
static const char *ark_package_check(const char *base, int companion, int verify, int *legacy)
{
	struct ark_file { const char *path, *sha; };
	static const struct ark_file nightly[] = {
		{ "Ark/chupathingy.exe", ARK_EXE_SHA256 },
		{ "Ark/SDL3.dll", ARK_SDL_SHA256 },
		{ "Ark/LICENSE.txt", ARK_LICENSE_SHA256 },
		{ "Ark/THIRD-PARTY-NOTICES.txt", ARK_NOTICES_SHA256 }
	};
	static const struct ark_file previous_nightly[] = {
		{ "Ark/chupathingy.exe", ARK_LEGACY_EXE_SHA256 },
		{ "Ark/SDL3.dll", ARK_SDL_SHA256 },
		{ "Ark/LICENSE.txt", ARK_LICENSE_SHA256 },
		{ "Ark/THIRD-PARTY-NOTICES.txt", ARK_LEGACY_NOTICES_SHA256 }
	};
	static const struct ark_file preview[] = {
		{ "Ark/" ARK_ODST_EXE, ARK_ODST_SHA256 },
		{ "Ark/odst/THIRD-PARTY-NOTICES.txt", ARK_ODST_NOTICES_SHA256 }
	};
	char path[PATH_SIZE];
	if (!base || !*base || strlen(base) + 64 >= sizeof(path))
		return "Ark/";
	const struct ark_file *files = companion ? preview : nightly;
	size_t count = companion ? SDL_arraysize(preview) : SDL_arraysize(nightly);
	for (size_t i = 0; i < count; ++i)
	{
		snprintf(path, sizeof(path), "%s%s", base, files[i].path);
		SDL_PathInfo info;
		if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || !info.size)
			return files[i].path;
		if (verify && !ark_file_matches(path, files[i].sha))
		{
			if (companion || i != 0 || !ark_file_matches(path, previous_nightly[0].sha))
				return files[i].path;
			files = previous_nightly;
		}
	}
	if (legacy) *legacy = files == previous_nightly;
	return NULL;
}

const char *ark_check_nightly(const char *base, int *legacy)
{
	*legacy = 0;
	return ark_package_check(base, 0, 1, legacy);
}

/* ChupathingyCE v0.9.3a shares Nightly's SDL and GPL license. Verify
 * the additional title binary and its own notices together at launch. */
int ark_stable_present(const char *base, int verify)
{
	char path[PATH_SIZE];
	SDL_PathInfo info;
	if (!base || strlen(base) + 64 >= sizeof(path))
		return 0;
	snprintf(path, sizeof(path), "%sArk/" ARK_STABLE_EXE, base);
	if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || !info.size ||
		(verify && !ark_file_matches(path, ARK_STABLE_SHA256)))
		return 0;
	snprintf(path, sizeof(path), "%sArk/" ARK_STABLE_NOTICES, base);
	return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE && info.size &&
		(!verify || ark_file_matches(path, ARK_STABLE_NOTICES_SHA256));
}

int ark_companion_present(const char *base)
{
	char path[PATH_SIZE];
	if (!base || !*base || strlen(base) + 64 >= sizeof(path)) return 0;
	snprintf(path, sizeof(path), "%sArk/" ARK_ODST_EXE, base);
	if (SDL_GetPathInfo(path, NULL)) return 1;
	/* An orphaned companion notice indicates an incomplete installation.
	 * Never silently route its ODST profile to Nightly. */
	snprintf(path, sizeof(path), "%sArk/odst/THIRD-PARTY-NOTICES.txt", base);
	return SDL_GetPathInfo(path, NULL) != 0;
}

const char *ark_package_problem(const char *base, int companion)
{
	return ark_package_check(base, companion, 1, NULL);
}

/* ChupathingyCE 0b53ca82180a content_map_header.h and halo2_files.c.
 * Several MCC games use version 13. Match Ark's footer precedence before
 * choosing a set. A truncated file in the selected set must fail closed. */
/* Direct MCC starts select a fixed scenario. A different, intact cache
 * renamed to that slot must not satisfy the requested mission. */
static int ark_mcc_file_matches(const unsigned char *header, Sint64 size, const char *id)
{
	Uint32 length;
	size_t n = strlen(id);
	memcpy(&length, header + 8, sizeof(length));
	return size == SDL_Swap32LE(length) && n > 0 && n < 32 &&
		header[0xc0 + n] == 0 && !SDL_strncasecmp((const char *)header + 0xc0, id, n);
}

static int ark_h3_cache(const char *folder, const char *id, int *complete)
{
	char file[PATH_SIZE];
	unsigned char header[0x4000];
	int n = snprintf(file, sizeof(file), "%s/%s.map", folder, id);
	if (n < 0 || n >= (int)sizeof(file))
		return 0;
	SDL_IOStream *stream = SDL_IOFromFile(file, "rb");
	if (!stream)
		return 0;
	Sint64 size = SDL_GetIOSize(stream);
	int valid = SDL_ReadIO(stream, header, sizeof(header)) == sizeof(header) &&
		!memcmp(header, "daeh\r\0\0\0", 8) && memcmp(header + 0x7fc, "toof", 4) &&
		memcmp(header + 0x37c, "toof", 4) && !memcmp(header + 0x3ffc, "toof", 4);
	SDL_CloseIO(stream);
	if (valid)
		*complete = ark_mcc_file_matches(header, size, id);
	return valid;
}

static int ark_has_level(const char *folder, int odst, int verify)
{
	/* halo2_files.h HALO3_FILES_LEVELS deliberately excludes the cutscenes. */
	static const char *const halo3[] = {
		"010_jungle", "020_base", "030_outskirts", "040_voi", "050_floodvoi",
		"070_waste", "100_citadel", "110_hc", "120_halo", "armory", "bunkerworld",
		"chill", "chillout", "construct", "cyberdyne", "deadlock", "descent", "docks",
		"fortress", "ghosttown", "guardian", "isolation", "riverworld", "salvation",
		"sandbox", "shrine", "sidewinder", "snowbound", "spacecamp", "warehouse", NULL
	};
	static const char *const rookie[] = {
		"c100", "c200", "h100", "l200", "l300", "sc100", "sc110", "sc120", "sc130", "sc140", "sc150", NULL
	};
	for (const char *const *level = odst ? rookie : halo3; *level; ++level)
	{
		char path[PATH_SIZE];
		SDL_PathInfo info;
		int n = snprintf(path, sizeof(path), "%s/%s.map", folder, *level);
		if (n > 0 && n < (int)sizeof(path) && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE)
		{
			int complete = 0;
			if (!verify || (ark_h3_cache(folder, *level, &complete) && complete))
				return 1;
		}
	}
	return 0;
}

/* sc130's second arena uses the extra BSP from its levl 3.1 insertion
 * records (tools/ark-patches/0001). Map-only copies can have a valid
 * campaign but would put the Firefight player in the other arena. */
static int ark_alpha_site_info(const char *folder)
{
	char file[PATH_SIZE];
	unsigned char record[0x30 + 0x98c0];
	int n = snprintf(file, sizeof(file), "%s/" ARK_ALPHA_SITE_INFO, folder);
	if (n < 0 || n >= (int)sizeof(file))
		return 0;
	SDL_IOStream *stream = SDL_IOFromFile(file, "rb");
	if (!stream)
		return 0;
	int valid = SDL_ReadIO(stream, record, sizeof(record)) == sizeof(record);
	SDL_CloseIO(stream);
	if (!valid || memcmp(record, "_blf", 4) ||
		memcmp(record + 0x30, "levl\x00\x00\x98\xc0\x00\x03\x00\x01", 12) ||
		memcmp(record + 0xf44, "c_sc130", sizeof("c_sc130")))
		return 0;
	const unsigned char *security = record + 0x1160 + 4 * 0xf10;
	const unsigned char *alpha = security + 0xf10;
	if (!security[0] || !(security[1] & 1) || !alpha[0] || !(alpha[1] & 1))
		return 0;
	/* Patch 0001 subtracts every active sibling's BSPs. A shared zone
	 * leaves no distinct Alpha Site BSP, even outside Security Zone. */
	for (int i = 0; i < 9; ++i)
	{
		const unsigned char *row = record + 0x1160 + i * 0xf10;
		if (row != alpha && row[0] && (row[1] & 1) && !memcmp(row + 2, alpha + 2, 2))
			return 0;
	}
	return 1;
}

static const char *ark_mcc_folder_problem(const char *root, int odst, int campaign, char *folder, struct ark_mcc_inventory *inventory)
{
	/* Ark selects by shared cache family, including a correctly typed
	 * cache under the other edition's folder. Never mix installations. */
	const char *const *local = ark_mcc_roots(odst);
	int complete = 0, found = 0;
	for (int i = 0; local[i] && !found; ++i)
		for (int nested = 0; nested <= 1 && !found; ++nested)
		{
			int n = snprintf(folder, PATH_SIZE, "%s/%s%s", root, local[i], nested ? "/maps" : "");
			found = n > 0 && n < (int)PATH_SIZE && ark_h3_cache(folder, "shared", &complete) &&
				ark_has_level(folder, odst, 0);
			if (found && inventory)
			{
				inventory->selected_root = local[i];
				inventory->nested_maps = nested;
			}
		}
#if HALO_MCC
	if (!found)
		found = steam_workshop_mcc_folder(ark_mcc_steam_maps(odst), folder, PATH_SIZE) &&
			ark_h3_cache(folder, "shared", &complete) && ark_has_level(folder, odst, 0);
	if (found && inventory && !inventory->selected_root)
		inventory->selected_root = "steam";
#endif
	if (!found)
		return "installation";
	if (!complete)
		return "shared.map";
	if (campaign && (!ark_h3_cache(folder, "campaign", &complete) || !complete))
		return "campaign.map";
	return NULL;
}

static const char *ark_mcc_level_problem(const char *folder, const char *mission, int arena)
{
	int complete;
	if (mission && (!ark_h3_cache(folder, mission, &complete) || !complete))
		return "scenario";
	if (ark_alpha_site(arena) && !ark_alpha_site_info(folder))
		return ARK_ALPHA_SITE_INFO;
	return NULL;
}

/* Milenko's mode_maps_ready (ChupathingyCE c76dff1c7e), Win64.
 * A nonempty UI cache is an installation marker only. */
const char *ark_shadowrun_marker(const char *base)
{
	static const char *const markers[] = {
		"Ark/assets_shadowrun/maps/ui.map",
		"Ark/assets_shadowrun_2005/maps/ui.map",
		"Ark/assets_shadowrun_r6/maps/ui.map"
	};
	if (!base || !*base)
		return NULL;
	for (int i = 0; i < (int)SDL_arraysize(markers); ++i)
	{
		char path[PATH_SIZE];
		SDL_PathInfo info;
		int n = snprintf(path, sizeof(path), "%s%s", base, markers[i]);
		if (n > 0 && n < (int)sizeof(path) && SDL_GetPathInfo(path, &info) &&
			info.type == SDL_PATHTYPE_FILE && info.size > 0)
			return markers[i];
	}
	return NULL;
}

#if HALO_MCC
/* BirchWoodGod, ChupathingyCE f8265a563f texture_head_read: even one
 * chunk needs the count, length and payload. Entries are addressed by map
 * references, so probe readability without assuming a record at byte zero. */
static int ark_h2_texture_readable(SDL_IOStream *stream, Uint64 size)
{
	unsigned char prefix[9], last;
	return size >= sizeof(prefix) && size <= 0x7fffffffffffffffULL &&
		SDL_ReadIO(stream, prefix, sizeof(prefix)) == sizeof(prefix) &&
		SDL_SeekIO(stream, (Sint64)size - 1, SDL_IO_SEEK_SET) == (Sint64)size - 1 &&
		SDL_ReadIO(stream, &last, 1) == 1;
}

/* BirchWoodGod, ChupathingyCE f8265a563f, h2_cache.c. Check MCC ranges
 * without expanding maps or allocating from an untrusted chunk count. */
static int ark_h2_support_ranges(SDL_IOStream *stream, const unsigned char *head, Uint64 size)
{
	Uint32 total, table, chunks;
	memcpy(&total, head + 8, 4);
	memcpy(&table, head + 0x310, 4);
	memcpy(&chunks, head + 0x314, 4);
	total = SDL_Swap32LE(total);
	table = SDL_Swap32LE(table);
	chunks = SDL_Swap32LE(chunks);
	if (memcmp(head + 0x37c, "toof", 4) || total <= 0x380 || total > 256u * 1024 * 1024 ||
		table < 0x380 || table > size || !chunks || chunks > (size - table) / 8 ||
		chunks != 1 + (total - 0x381) / 0x40000 || SDL_SeekIO(stream, table, SDL_IO_SEEK_SET) != (Sint64)table)
		return 0;
	Uint64 table_end = (Uint64)table + chunks * 8;
	while (chunks)
	{
		Uint32 entries[64][2];
		Uint32 count = chunks > 64 ? 64 : chunks;
		size_t bytes = count * sizeof(entries[0]);
		if (SDL_ReadIO(stream, entries, bytes) != bytes)
			return 0;
		for (Uint32 i = 0; i < count; ++i)
		{
			Uint32 length = SDL_Swap32LE(entries[i][0]);
			Uint32 offset = SDL_Swap32LE(entries[i][1]);
			if (length & 0x80000000u)
			{
				length = 0u - length;
				/* The lazy reader addresses fixed-size chunks. Only the
				 * final chunk may have fewer bytes than a full page. */
				Uint32 needed = chunks - i == 1 ? 1 + (total - 0x381) % 0x40000 : 0x40000;
				if (length < needed || length > 0x40000)
					return 0;
			}
			else if (length <= 2 || length > 0x80000)
				return 0;
			if (offset < 0x380 || offset > size || length > size - offset ||
				(offset < table_end && (Uint64)offset + length > table))
				return 0;
		}
		chunks -= count;
	}
	return 1;
}
#endif

/* Milenko, ChupathingyCE 65587d4804 halo2_files.c. Inspect one Steam
 * folder only. The component can independently select an Xbox or local set. */
/* -1 leaves discovery to the runtime when Steam is unavailable. */
int ark_h2_steam_scenario_matches(int level)
{
#if HALO_MCC
	char folder[PATH_SIZE], path[PATH_SIZE], expected[128];
	if (level <= 0 || level >= (int)SDL_arraysize(h2_levels))
		return 0;
	if (!steam_workshop_mcc_folder("halo2/h2_maps_win64_dx11", folder, sizeof(folder)))
		return -1;
	const char *id = h2_levels[level].scenario;
	int n = snprintf(path, sizeof(path), "%s/%s.map", folder, id);
	if (n <= 0 || n >= (int)sizeof(path))
		return 0;
	SDL_IOStream *stream = SDL_IOFromFile(path, "rb");
	if (!stream)
		return 0;
	unsigned char head[0x380];
	size_t bytes = SDL_ReadIO(stream, head, sizeof(head));
	SDL_CloseIO(stream);
	n = snprintf(expected, sizeof(expected), "scenarios\\solo\\%s\\%s", id, id);
	return bytes == sizeof(head) && !memcmp(head, "daeh\r\0\0\0", 8) &&
		n > 0 && n < (int)sizeof(expected) && !memcmp(head + 0xd0, expected, n + 1);
#else
	(void)level;
	return -1;
#endif
}

const char *ark_halo2_steam_problem(void)
{
#if HALO_MCC
	char folder[PATH_SIZE], path[PATH_SIZE];
	if (!steam_workshop_mcc_folder("halo2/h2_maps_win64_dx11", folder, sizeof(folder)))
		return "installation";
	static const char *const files[] = { "shared.map", "mainmenu.map", "single_player_shared.map", "textures.dat" };
	for (int i = 0; i < (int)SDL_arraysize(files); ++i)
	{
		SDL_PathInfo info;
		int n = snprintf(path, sizeof(path), "%s/%s", folder, files[i]);
		if (n <= 0 || n >= (int)sizeof(path) || !SDL_GetPathInfo(path, &info) ||
			info.type != SDL_PATHTYPE_FILE || !info.size)
			return files[i];
		unsigned char head[0x380];
		SDL_IOStream *stream = SDL_IOFromFile(path, "rb");
		if (!stream)
			return files[i];
		if (!strcmp(files[i], "textures.dat"))
		{
			int available = ark_h2_texture_readable(stream, info.size);
			SDL_CloseIO(stream);
			if (!available)
				return files[i];
			continue;
		}
		size_t bytes = SDL_ReadIO(stream, head, sizeof(head));
		int readable = bytes == sizeof(head) && ark_h2_support_ranges(stream, head, info.size);
		SDL_CloseIO(stream);
		size_t stem = strlen(files[i]) - 4;
		if (!readable || memcmp(head, "daeh\r\0\0\0", 8) ||
			memcmp(head + 0xd0, "scenarios\\", 10) || head[0xb0 + stem] ||
			SDL_strncasecmp((const char *)head + 0xb0, files[i], stem))
			return files[i];
	}
	return NULL;
#else
	return "installation";
#endif
}

void ark_mcc_inventory_read(const char *base, int odst, struct ark_mcc_inventory *inventory)
{
	char root[PATH_SIZE], folder[PATH_SIZE];
	const struct ark_mission *missions = odst ? ark_odst_missions : ark_h3_missions;
	int count = odst ? ARK_ODST_MISSION_COUNT : ARK_H3_MISSION_COUNT;
	const char *problem = "installation";
	memset(inventory, 0, sizeof(*inventory));
	if (base && *base && strlen(base) + 64 < sizeof(root))
	{
		snprintf(root, sizeof(root), "%sArk", base);
		problem = ark_mcc_folder_problem(root, odst, 1, folder, inventory);
	}
	/* campaign.map is checked last and is optional for the title menu. */
	inventory->shared_problem = problem && strcmp(problem, "campaign.map") ? problem : NULL;
	inventory->campaign_verified = !problem;
	inventory->level_verified = !inventory->shared_problem && ark_has_level(folder, odst, 1);
	for (int m = 0; m < count; ++m)
		inventory->missions[m] = problem ? problem : ark_mcc_level_problem(folder, missions[m].id, -1);
	if (odst)
		for (int a = 0; a < ARK_ODST_ARENA_COUNT; ++a)
			inventory->arenas[a] = problem ? problem : ark_mcc_level_problem(folder, ark_odst_arenas[a].id, a);
}
