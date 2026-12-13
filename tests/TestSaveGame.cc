// Copyright © 2022-2023 GothicKit Contributors.
// SPDX-License-Identifier: MIT
#include <doctest/doctest.h>
#include <zenkit/SaveGame.hh>
#include <zenkit/World.hh>

#include <cmath>

struct PackedVob {
	std::string_view visual;
	float x;
	zenkit::AnimationType anim_mode;
	std::int32_t bias;
	bool ambient;
};

// Packed VOBs in samples/G2/Save, as written by Gothic 2 (bit1: anim mode 8-9, bias 10-14, ambient 15).
static PackedVob const G2_PACKED_VOBS[] = {
    {"NW_NATURE_TANNE_75P.3DS", 46839.53f, zenkit::AnimationType::WIND, 0, false},
    {"NW_NATURE_GRASSGROUP_01.3DS", 25806.35f, zenkit::AnimationType::WIND_ALT, 0, false},
    {"NW_HARBOUR_ROPE_01.3DS", -10093.40f, zenkit::AnimationType::NONE, 0, true},
    {"NW_CITY_CARPET_01.3DS", 30082.00f, zenkit::AnimationType::NONE, 1, false},
};

static std::shared_ptr<zenkit::VirtualObject>
find_vob(std::vector<std::shared_ptr<zenkit::VirtualObject>> const& vobs, std::string_view visual, float x) {
	for (auto& vob : vobs) {
		if (vob->visual && vob->visual->name == visual && std::abs(vob->position.x - x) < 1) return vob;
		if (auto child = find_vob(vob->children, visual, x)) return child;
	}
	return nullptr;
}

static void check_packed_vobs(std::vector<std::shared_ptr<zenkit::VirtualObject>> const& vobs) {
	for (auto& expected : G2_PACKED_VOBS) {
		auto vob = find_vob(vobs, expected.visual, expected.x);
		REQUIRE(vob);
		CHECK_EQ(vob->anim_mode, expected.anim_mode);
		CHECK_EQ(vob->bias, expected.bias);
		CHECK_EQ(vob->ambient, expected.ambient);
	}
}

TEST_SUITE("SaveGame") {
	TEST_CASE("SaveGame.load(GOTHIC1)") {
		zenkit::SaveGame save {zenkit::GameVersion::GOTHIC_1};
		save.load("./samples/G1/Save");

		CHECK_EQ(save.metadata.title, "sds");
		CHECK_EQ(save.metadata.world, "WORLD");
		CHECK_EQ(save.metadata.time_day, 0);
		CHECK_EQ(save.metadata.time_hour, 8);
		CHECK_EQ(save.metadata.time_minute, 6);
		CHECK_EQ(save.metadata.save_date, "24.12.2022 - 21:36");
		CHECK_EQ(save.metadata.version_major, 1);
		CHECK_EQ(save.metadata.version_minor, 87);
		CHECK_EQ(save.metadata.play_time_seconds, 49);

		CHECK_EQ(save.state.day, 0);
		CHECK_EQ(save.state.hour, 8);
		CHECK_EQ(save.state.minute, 6);

		// Try to parse the world data.
		auto wld = save.load_world();

		// TODO: Add more checks
	}

	TEST_CASE("SaveGame.load(GOTHIC1,BINARY)") {
		zenkit::SaveGame save {zenkit::GameVersion::GOTHIC_1};
		save.load("./samples/G1/SaveFast");

		CHECK_EQ(save.metadata.title, "sds_fast");
		CHECK_EQ(save.metadata.world, "WORLD");
		CHECK_EQ(save.metadata.time_day, 0);
		CHECK_EQ(save.metadata.time_hour, 8);
		CHECK_EQ(save.metadata.time_minute, 6);
		CHECK_EQ(save.metadata.save_date, "28.12.2022 - 19:32");
		CHECK_EQ(save.metadata.version_major, 1);
		CHECK_EQ(save.metadata.version_minor, 87);
		CHECK_EQ(save.metadata.play_time_seconds, 60);

		CHECK_EQ(save.state.day, 0);
		CHECK_EQ(save.state.hour, 8);
		CHECK_EQ(save.state.minute, 6);

		// Try to parse the world data.
		auto wld = save.load_world();

		// TODO: Add more checks
	}

	TEST_CASE("SaveGame.load(GOTHIC2)") {
		zenkit::Logger::set_default(zenkit::LogLevel::DEBUG);
		zenkit::SaveGame save {zenkit::GameVersion::GOTHIC_2};
		save.load("./samples/G2/Save");

		CHECK_EQ(save.metadata.title, "uwuowo");
		CHECK_EQ(save.metadata.world, "NEWWORLD");
		CHECK_EQ(save.metadata.time_day, 0);
		CHECK_EQ(save.metadata.time_hour, 12);
		CHECK_EQ(save.metadata.time_minute, 28);
		CHECK_EQ(save.metadata.save_date, "28.12.2022 - 18:26");
		CHECK_EQ(save.metadata.version_major, 2);
		CHECK_EQ(save.metadata.version_minor, 6);
		CHECK_EQ(save.metadata.play_time_seconds, 1277);
		CHECK_EQ(save.metadata.version_point, 0);
		CHECK_EQ(save.metadata.version_int, 0);
		CHECK_EQ(save.metadata.version_app_name, "Gothic II - 2.6 (fix)");

		CHECK_EQ(save.state.day, 0);
		CHECK_EQ(save.state.hour, 12);
		CHECK_EQ(save.state.minute, 28);

		auto wld = save.load_world();
		check_packed_vobs(wld->world_vobs);
	}

	TEST_CASE("SaveGame.dump(GOTHIC2,packed)") {
		zenkit::SaveGame save {zenkit::GameVersion::GOTHIC_2};
		save.load("./samples/G2/Save");
		auto wld = save.load_world();

		std::vector<std::byte> data;
		auto w = zenkit::Write::to(&data);
		auto aw = zenkit::WriteArchive::to(w.get(), zenkit::ArchiveFormat::BINARY);
		zenkit::VirtualObject::enable_packed_save(true);
		for (auto& expected : G2_PACKED_VOBS) {
			aw->write_object(find_vob(wld->world_vobs, expected.visual, expected.x), zenkit::GameVersion::GOTHIC_2);
		}
		zenkit::VirtualObject::enable_packed_save(false);

		auto r = zenkit::Read::from(&data);
		auto ar = zenkit::ReadArchive::from(r.get());
		std::vector<std::shared_ptr<zenkit::VirtualObject>> vobs;
		for (auto i = 0u; i < std::size(G2_PACKED_VOBS); ++i) {
			vobs.push_back(ar->read_object<zenkit::VirtualObject>(zenkit::GameVersion::GOTHIC_2));
		}
		check_packed_vobs(vobs);
	}

	TEST_CASE("SaveGame.load(GOTHIC2,BINARY)") {
		zenkit::SaveGame save {zenkit::GameVersion::GOTHIC_2};
		save.load("./samples/G2/SaveFast");

		CHECK_EQ(save.metadata.title, "inminevalley");
		CHECK_EQ(save.metadata.world, "OLDWORLD");
		CHECK_EQ(save.metadata.time_day, 0);
		CHECK_EQ(save.metadata.time_hour, 0);
		CHECK_EQ(save.metadata.time_minute, 0);
		CHECK_EQ(save.metadata.save_date, "3.10.2022 - 11:15");
		CHECK_EQ(save.metadata.version_major, 2);
		CHECK_EQ(save.metadata.version_minor, 6);
		CHECK_EQ(save.metadata.play_time_seconds, 433);
		CHECK_EQ(save.metadata.version_point, 0);
		CHECK_EQ(save.metadata.version_int, 0);
		CHECK_EQ(save.metadata.version_app_name, "Gothic II - 2.6 (fix)");

		CHECK_EQ(save.state.day, 0);
		CHECK_EQ(save.state.hour, 0);
		CHECK_EQ(save.state.minute, 0);

		auto wld = save.load_world();
		// TODO: Add more checks
	}
}
