/*
 * ptyxis-panes.h
 *
 * Copyright 2026 NUR_SUDDEN
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <adwaita.h>

#include "ptyxis-tab.h"

G_BEGIN_DECLS

#define PTYXIS_TYPE_PANES (ptyxis_panes_get_type())

G_DECLARE_FINAL_TYPE (PtyxisPanes, ptyxis_panes, PTYXIS, PANES, GtkWidget)

GtkWidget   *ptyxis_panes_new           (PtyxisTab        *tab);
PtyxisPanes *ptyxis_panes_from_tab      (PtyxisTab        *tab);
AdwTabPage  *ptyxis_panes_get_page      (PtyxisPanes      *self);
void         ptyxis_panes_bind_page     (PtyxisPanes      *self,
                                         AdwTabPage       *page);
PtyxisTab   *ptyxis_panes_get_active    (PtyxisPanes      *self);
void         ptyxis_panes_set_active    (PtyxisPanes      *self,
                                         PtyxisTab        *tab);
GPtrArray   *ptyxis_panes_list_tabs     (PtyxisPanes      *self);
guint        ptyxis_panes_get_n_tabs    (PtyxisPanes      *self);
void         ptyxis_panes_split         (PtyxisPanes      *self,
                                         GtkOrientation    orientation,
                                         PtyxisTab        *new_tab);
void         ptyxis_panes_remove        (PtyxisPanes      *self,
                                         PtyxisTab        *tab);
gboolean     ptyxis_panes_move_focus    (PtyxisPanes      *self,
                                         GtkDirectionType  direction);
void         ptyxis_panes_get_grid_size (PtyxisPanes      *self,
                                         guint            *columns,
                                         guint            *rows);

G_END_DECLS
