/**
 * @file M8015.cpp
 * @author creality
 *
 * @version 0.1
 * @date 2021-12-15
 *
 * @copyright Copyright (c) 2021
 *
 */
#include "../gcode/gcode.h"
#include "../module/planner.h"
#include "../module/stepper.h"
#include "../module/probe.h"
#include "../module/settings.h"
// #include "../../../Configuration_adv.h"
#include "../feature/bedlevel/bedlevel.h"
#include "../feature/bedlevel/abl/bbl.h"
#include "AutoOffset.h"
#include "../lcd/dwin/creality/dwin.h"
#if ENABLED(DWIN_DIAG_LOG)
  #include "DiagLog.h"
#endif


/**
 *One key to obtain z-axis offset value
 */
void GcodeSuite::M8015()
{
  const bool wLevel = parser.seen('S') ? parser.value_bool() : true; // S0: Get Z offset without leveling; S1: Get Z offset with leveling
  // SERIAL_ECHOLNPGM("M8015: Trying to get Z offset value...");
  float zOffset = 0;

  // Remembered so the printer keeps printing with compensation afterwards.
  #if HAS_LEVELING
    const bool leveling_was = planner.leveling_active;
  #endif

  // The mesh is left alone. Leveling is switched off around every probe, so the
  // measurement runs on a flat reference anyway; zeroing the stored grid here
  // only meant that a Z offset taken on its own (S0) saved an empty mesh.

  if (motion.axis_is_trusted(Z_AXIS))
  {
    DISABLE_AXIS_Z();   // Release the z-axis motor. If not released, the second adjustment data will be abnormal and cannot be cleared.
    probe.offset.z = 0; // Clear data to prevent secondary overlapping of data
  }
  // gcode.process_subcommands_now_P(PSTR("G28"));
  // probe.auto_get_offset(); //One-click high logic
  HMI_flag.leveling_offset_flag = true;
  HMI_flag.Pressure_Height_end = false; // A stale "done" flag from an earlier run must not survive a failure.
  checkkey = ONE_HIGH;
  if (getZOffset(1, 1, 1, &zOffset))
  {
    if (HMI_flag.Need_boot_flag) // Booting
    {
      HMI_flag.boot_step = Set_levelling; // Set the current step to the boot completion flag and save it
      // Save_Boot_Step_Value();//Save the boot boot steps
    }
    // else
    // {
    // getZOffset() already stored and saved the offset through SET_Z_OFFSET().
    // probe.offset.z -= NOZ_AUTO_OFT_MM; // Press down the final Z-axis compensation value by 0.02mm. Rock_20230516
    // TERN_(EEPROM_SETTINGS, settings.save());
    // TERN_(USE_AUTOZ_TOOL_2, DWIN_CompletedHeight());
    RUN_AND_WAIT_GCODE_CMD("G28", true); // Get the home point first before measuring
    SERIAL_ECHOLNPGM("M8015 succeeded in getting Z offset.");
    SERIAL_ECHOLN("Z Offset: ", probe.offset.z);
    if (wLevel){

      HMI_flag.leveling_offset_flag = false;
      HMI_flag.Pressure_Height_end = true;

    }else{
    // No leveling follows, so only the offset changes: restore the leveling state
    // the printer had before this menu action and store the new offset.
    TERN_(HAS_LEVELING, set_bed_leveling_enabled(leveling_was));
    settings.save(); // Save Z offset to EEPROM
    Goto_MainMenu();
    }
  }
  else // Failed against high
  {
    HMI_flag.leveling_offset_flag=false; //test failed
    // The offset was cleared before measuring. Restore the stored values, so a
    // failed measurement cannot leave the printer running with no Z offset and
    // no bed compensation.
    TERN_(EEPROM_SETTINGS, (void)settings.load());
    TERN_(HAS_LEVELING, set_bed_leveling_enabled(leveling_was));
    checkkey=POPUP_CONFIRM;
    Popup_window_boot(High_faild_clear);//An interface pops up indicating that the height adjustment failed.
    SERIAL_ECHOLNPGM("M8015 failed to get Z offset.");
    TERN_(DWIN_DIAG_LOG, diag_note(PSTR("M8015 Z offset failed")));
  }
}
