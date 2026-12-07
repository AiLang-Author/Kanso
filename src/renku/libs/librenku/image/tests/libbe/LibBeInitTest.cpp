/* Not in librenku_tests. A link of this file with renku_app, renku_support,
 * renku_storage, and librenku still fails. create_port and debugger resolve.
 * Missing symbols (other lanes):
 * acquire_sem_etc, create_sem, delete_sem, release_sem,
 * spawn_thread, resume_thread, exit_thread, kill_thread, wait_for_thread,
 * find_thread, load_image, _get_team_info, _get_thread_info,
 * __recursive_lock_lock, __recursive_lock_unlock,
 * __rw_lock_init, __rw_lock_read_lock, __rw_lock_read_unlock,
 * __rw_lock_write_lock, __rw_lock_write_unlock,
 * __initialize_locale_kit, fs_stat_index,
 * fs_read_attr, fs_write_attr, fs_stat_attr, fs_stat_dev, dev_for_path,
 * next_dev, convert_from_stat_beos, convert_to_stat_beos,
 * _kern_close, _kern_create_dir, _kern_create_symlink, _kern_dup,
 * _kern_entry_ref_to_path, _kern_fsync, _kern_lock_node, _kern_open,
 * _kern_open_attr_dir, _kern_open_dir, _kern_open_dir_entry_ref,
 * _kern_open_entry_ref, _kern_open_parent_dir, _kern_open_query, _kern_read,
 * _kern_read_dir, _kern_read_link, _kern_read_stat, _kern_remove_attr,
 * _kern_remove_dir, _kern_rename, _kern_rename_attr,
 * _kern_reserve_address_range, _kern_rewind_dir, _kern_seek,
 * _kern_start_watching, _kern_stop_notifying, _kern_stop_watching,
 * _kern_transfer_area, _kern_unlink, _kern_unlock_node, _kern_write,
 * _kern_write_fs_info, _kern_write_stat,
 * BPrivate::get_launch_daemon_port, get_token_list, get_window_info,
 * current_workspace, _init_interface_kit_, _init_menu_info_,
 * reconnect_bitmaps_to_app_server, reconnect_pictures_to_app_server,
 * B_MAIN_SCREEN_ID, BBitmap, BWindow, BDragger, BGradient and subclasses,
 * BIconUtils, BPoint, BRect, BRegion, BShape, BMenuWindow.
 */

#include <Application.h>
#include <Roster.h>
#include <TokenSpace.h>

#include <gtest/gtest.h>

extern "C" void initialize_before(image_id);

static void (*const force_libbe_init)(image_id) = &initialize_before;

TEST(L4LibBe, InitHooksRan)
{
	(void)force_libbe_init;
	EXPECT_EQ(be_app, nullptr);
	EXPECT_NE(be_roster, nullptr);
	EXPECT_NE(&BPrivate::gDefaultTokens, nullptr);
}
