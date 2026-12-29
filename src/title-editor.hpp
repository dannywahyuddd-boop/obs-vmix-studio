/*
OBS vMix Studio UI - Title Editor Module
Copyright (C) 2026 Multimaxx Production

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.
*/

#pragma once

#include <string>

namespace vmix_title {

bool is_title_scene(const std::string &scene_name);
void open_title_editor(const std::string &scene_name = "");
void create_title_input_dialog();
void handle_scene_renamed(const std::string &old_name, const std::string &new_name);
void handle_scene_deleted(const std::string &scene_name);
void cleanup_title_editor();

} // namespace vmix_title
