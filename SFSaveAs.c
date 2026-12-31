/*
 *  SFeditor - Star Fighter 3000 map/mission editor
 *  Save dialogue box
 *  Copyright (C) 2001 Christopher Bazley
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public Licence as published by
 *  the Free Software Foundation; either version 2 of the Licence, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public Licence for more details.
 *
 *  You should have received a copy of the GNU General Public Licence
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#include <stdint.h>
#include "strb.h"
#include "OSFSCntrl.h"
#include "stdlib.h"

#include "event.h"
#include "toolbox.h"
#include "saveas.h"

#include "Err.h"
#include "Macros.h"
#include "FileUtils.h"
#include "msgtrans.h"
#include "Debug.h"
#include "StrExtra.h"

#include "Session.h"
#include "MissFiles.h"
#include "MapFiles.h"
#include "Utils.h"
#include "EditWin.h"
#include "SFSaveAs.h"
#include "DataType.h"
#include "FilePaths.h"

#ifdef USE_OPTIONAL
#include "Optional.h"
#endif

static DataType data_type;

/* ---------------- Private functions ---------------- */

static int about_to_be_shown(int32_t const event_code, ToolboxEvent *const event,
  IdBlock *const id_block, void *const handle)
{
  assert(event_code == SaveAs_AboutToBeShown);
  NOT_USED(event_code);
  NOT_USED(event);
  NOT_USED(handle);

  void *edit_win;
  ON_ERR_RPT_RTN_V(toolbox_get_client_handle(0, id_block->ancestor_id,
    &edit_win), 0);
  EditSession *const session = EditWin_get_session(edit_win);

  /* Which file this is depends on which menu entries we came through to open
     the dialogue box */
  ComponentId grandparent_component;

  ON_ERR_RPT_RTN_V(toolbox_get_parent(0, id_block->parent_id, NULL,
  &grandparent_component), 1);

  if (Session_get_ui_type(session) == UI_TYPE_MISSION) {
    data_type = MissFiles_get_data_type(grandparent_component);
  } else {
    data_type = MapFiles_get_data_type(grandparent_component);
  }

  E(saveas_set_file_type(0, id_block->self_id,
    data_type_to_file_type(data_type)));

  _Optional char *const savepath = Session_get_file_name_for_save(
    session, data_type);

  if (savepath != NULL) {
    E(saveas_set_file_name(0, id_block->self_id, &*savepath));
    free(savepath);
  }

  return 1; /* claim event */
}

static int save_to_file(int32_t const event_code, ToolboxEvent *const event,
  IdBlock *const id_block, void *const handle)
{
  NOT_USED(handle);
  assert(event_code == SaveAs_SaveToFile);
  NOT_USED(event_code);
  SaveAsSaveToFileEvent *const sastf = (SaveAsSaveToFileEvent *)event;
  bool success = false;

  void *edit_win;
  ON_ERR_RPT_RTN_V(toolbox_get_client_handle(0, id_block->ancestor_id,
    &edit_win), 0);

  EditSession *const session = EditWin_get_session(edit_win);

  /* Warn if we are about to save to a different file path and a file of
     that name already exists */
  STRB_DECL_ALLOC(canonicalised, 0);
  if (!E(os_fscontrol_canonicalise_sb(canonicalised, NULL, NULL, sastf->filename))) {
    _Optional char *const old_filename = Session_get_file_name(session, data_type);

    if (old_filename && stricmp(&*old_filename, strb_cptr(canonicalised)) != 0 &&
        file_exists(strb_cptr(canonicalised)) &&
        stricmp(sastf->filename, "<Wimp$Scrap>") != 0) {

      if (dialogue_confirm(msgs_lookup_subn("FileOv", 1, strb_cptr(canonicalised)),
          "OvBut")) {
        success = Session_save_file(session, data_type, strb_ptr(canonicalised));
      }
    } else {
      success = Session_save_file(session, data_type, strb_ptr(canonicalised));
    }
  }
  strb_free(canonicalised);
  saveas_file_save_completed(success, id_block->self_id, sastf->filename);

  return 1; /* claim event */
}

static int save_completed(int32_t const event_code, ToolboxEvent *const event,
  IdBlock *const id_block, void *const handle)
{
  NOT_USED(handle);
  assert(event_code == SaveAs_SaveCompleted);
  NOT_USED(event_code);
  SaveAsSaveCompletedEvent *const sasc = (SaveAsSaveCompletedEvent *)event;

  void *edit_win;
  ON_ERR_RPT_RTN_V(toolbox_get_client_handle(0, id_block->ancestor_id,
    &edit_win), 0);

  EditSession *const session = EditWin_get_session(edit_win);

  if (TEST_BITS(sasc->hdr.flags, SaveAs_DestinationSafe))
  {
    Session_notify_saved(session, data_type, sasc->filename);
  }

  return 1; /* claim event */
}

/* ---------------- Public functions ---------------- */

void sfsaveas_created(ObjectId const id)
{
  static const struct {
    int32_t event_code;
    ToolboxEventHandler *handler;
  } handlers[] = {
    { SaveAs_AboutToBeShown, about_to_be_shown },
    { SaveAs_SaveCompleted, save_completed },
    { SaveAs_SaveToFile, save_to_file },
  };

  for (size_t i = 0; i < ARRAY_SIZE(handlers); ++i) {
    EF(event_register_toolbox_handler(id, handlers[i].event_code,
                                      handlers[i].handler, &data_type));
  }
}
