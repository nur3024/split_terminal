/*
 * ptyxis-panes.c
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

#include "config.h"

#include "ptyxis-panes.h"
#include "ptyxis-window.h"

/*
 * PtyxisPanes is the child of every AdwTabPage. It holds a tree of GtkPaned
 * whose leaves are PtyxisTab, each with its own terminal and process. One
 * leaf is "active": the one that was most recently focused. The page title,
 * icon and all window actions follow the active leaf.
 */
struct _PtyxisPanes
{
  GtkWidget      parent_instance;
  GtkWidget     *root;
  PtyxisTab     *active;
  GBindingGroup *page_bindings;
};

G_DEFINE_FINAL_TYPE (PtyxisPanes, ptyxis_panes, GTK_TYPE_WIDGET)

static void
collect_tabs (GtkWidget *widget,
              GPtrArray *tabs)
{
  if (PTYXIS_IS_TAB (widget))
    {
      g_ptr_array_add (tabs, g_object_ref (widget));
    }
  else if (GTK_IS_PANED (widget))
    {
      collect_tabs (gtk_paned_get_start_child (GTK_PANED (widget)), tabs);
      collect_tabs (gtk_paned_get_end_child (GTK_PANED (widget)), tabs);
    }
}

static PtyxisTab *
first_tab (GtkWidget *widget)
{
  while (GTK_IS_PANED (widget))
    widget = gtk_paned_get_start_child (GTK_PANED (widget));

  return PTYXIS_IS_TAB (widget) ? PTYXIS_TAB (widget) : NULL;
}

/* Put @child where @old currently is. @old is released from its parent. */
static void
replace_child (PtyxisPanes *self,
               GtkWidget   *old,
               GtkWidget   *child)
{
  GtkWidget *parent = gtk_widget_get_parent (old);

  if (GTK_IS_PANED (parent))
    {
      GtkPaned *paned = GTK_PANED (parent);
      int position = gtk_paned_get_position (paned);

      if (gtk_paned_get_start_child (paned) == old)
        gtk_paned_set_start_child (paned, child);
      else
        gtk_paned_set_end_child (paned, child);

      gtk_paned_set_position (paned, position);
    }
  else
    {
      g_assert (self->root == old);

      gtk_widget_unparent (old);
      self->root = child;

      if (child != NULL)
        gtk_widget_set_parent (child, GTK_WIDGET (self));
    }
}

static gboolean
contains_focus (PtyxisPanes *self)
{
  GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (self));
  GtkWidget *focus = root ? gtk_root_get_focus (root) : NULL;

  return focus != NULL && gtk_widget_is_ancestor (focus, GTK_WIDGET (self));
}

/* GtkPaned complains if a focused descendant is moved out from under it */
static void
release_focus (PtyxisPanes *self)
{
  if (contains_focus (self))
    gtk_root_set_focus (gtk_widget_get_root (GTK_WIDGET (self)), NULL);
}

static void
ptyxis_panes_dispose (GObject *object)
{
  PtyxisPanes *self = (PtyxisPanes *)object;

  self->active = NULL;
  g_clear_object (&self->page_bindings);
  g_clear_pointer (&self->root, gtk_widget_unparent);

  G_OBJECT_CLASS (ptyxis_panes_parent_class)->dispose (object);
}

static void
ptyxis_panes_class_init (PtyxisPanesClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = ptyxis_panes_dispose;

  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BIN_LAYOUT);
}

static void
ptyxis_panes_init (PtyxisPanes *self)
{
  self->page_bindings = g_binding_group_new ();
}

GtkWidget *
ptyxis_panes_new (PtyxisTab *tab)
{
  g_autoptr(PtyxisTab) hold = NULL;
  PtyxisPanes *previous;
  PtyxisPanes *self;

  g_return_val_if_fail (PTYXIS_IS_TAB (tab), NULL);

  hold = g_object_ref (tab);

  /* A tab restored by "Undo Close Tab" may still sit in its closed page */
  if ((previous = ptyxis_panes_from_tab (tab)))
    ptyxis_panes_remove (previous, tab);

  self = g_object_new (PTYXIS_TYPE_PANES, NULL);
  self->root = GTK_WIDGET (tab);
  gtk_widget_set_parent (self->root, GTK_WIDGET (self));
  ptyxis_panes_set_active (self, tab);

  return GTK_WIDGET (self);
}

PtyxisPanes *
ptyxis_panes_from_tab (PtyxisTab *tab)
{
  g_return_val_if_fail (PTYXIS_IS_TAB (tab), NULL);

  return (PtyxisPanes *)gtk_widget_get_ancestor (GTK_WIDGET (tab), PTYXIS_TYPE_PANES);
}

AdwTabPage *
ptyxis_panes_get_page (PtyxisPanes *self)
{
  GtkWidget *view;

  g_return_val_if_fail (PTYXIS_IS_PANES (self), NULL);

  if (!(view = gtk_widget_get_ancestor (GTK_WIDGET (self), ADW_TYPE_TAB_VIEW)))
    return NULL;

  return adw_tab_view_get_page (ADW_TAB_VIEW (view), GTK_WIDGET (self));
}

void
ptyxis_panes_bind_page (PtyxisPanes *self,
                        AdwTabPage  *page)
{
  g_return_if_fail (PTYXIS_IS_PANES (self));
  g_return_if_fail (ADW_IS_TAB_PAGE (page));

  g_binding_group_bind (self->page_bindings, "title", page, "title", G_BINDING_SYNC_CREATE);
  g_binding_group_bind (self->page_bindings, "icon", page, "icon", G_BINDING_SYNC_CREATE);
  g_binding_group_bind (self->page_bindings, "indicator-icon", page, "indicator-icon", G_BINDING_SYNC_CREATE);
}

PtyxisTab *
ptyxis_panes_get_active (PtyxisPanes *self)
{
  g_return_val_if_fail (PTYXIS_IS_PANES (self), NULL);

  return self->active;
}

void
ptyxis_panes_set_active (PtyxisPanes *self,
                         PtyxisTab   *tab)
{
  GtkWidget *window;

  g_return_if_fail (PTYXIS_IS_PANES (self));
  g_return_if_fail (!tab || PTYXIS_IS_TAB (tab));

  if (self->active == tab || self->page_bindings == NULL)
    return;

  self->active = tab;
  g_binding_group_set_source (self->page_bindings, tab);

  if ((window = gtk_widget_get_ancestor (GTK_WIDGET (self), PTYXIS_TYPE_WINDOW)))
    ptyxis_window_panes_changed (PTYXIS_WINDOW (window), self);
}

/**
 * ptyxis_panes_list_tabs:
 *
 * Returns: (transfer full) (element-type PtyxisTab): every tab in the tree
 */
GPtrArray *
ptyxis_panes_list_tabs (PtyxisPanes *self)
{
  GPtrArray *tabs;

  g_return_val_if_fail (PTYXIS_IS_PANES (self), NULL);

  tabs = g_ptr_array_new_with_free_func (g_object_unref);
  collect_tabs (self->root, tabs);

  return tabs;
}

guint
ptyxis_panes_get_n_tabs (PtyxisPanes *self)
{
  g_autoptr(GPtrArray) tabs = ptyxis_panes_list_tabs (self);

  return tabs->len;
}

void
ptyxis_panes_split (PtyxisPanes    *self,
                    GtkOrientation  orientation,
                    PtyxisTab      *new_tab)
{
  g_autoptr(GtkWidget) target = NULL;
  GtkWidget *paned;
  int extent;

  g_return_if_fail (PTYXIS_IS_PANES (self));
  g_return_if_fail (PTYXIS_IS_TAB (new_tab));
  g_return_if_fail (self->active != NULL);

  target = g_object_ref (GTK_WIDGET (self->active));

  if (orientation == GTK_ORIENTATION_HORIZONTAL)
    extent = gtk_widget_get_width (target);
  else
    extent = gtk_widget_get_height (target);

  release_focus (self);

  paned = g_object_new (GTK_TYPE_PANED,
                        "orientation", orientation,
                        "resize-start-child", TRUE,
                        "resize-end-child", TRUE,
                        "shrink-start-child", FALSE,
                        "shrink-end-child", FALSE,
                        NULL);

  replace_child (self, target, paned);
  gtk_paned_set_start_child (GTK_PANED (paned), target);
  gtk_paned_set_end_child (GTK_PANED (paned), GTK_WIDGET (new_tab));
  gtk_paned_set_position (GTK_PANED (paned), extent / 2);

  ptyxis_panes_set_active (self, new_tab);
  ptyxis_tab_grab_focus (new_tab);

  /* The number of panes changed even if the active one did not */
  {
    GtkWidget *window = gtk_widget_get_ancestor (GTK_WIDGET (self), PTYXIS_TYPE_WINDOW);

    if (window != NULL)
      ptyxis_window_panes_changed (PTYXIS_WINDOW (window), self);
  }
}

/**
 * ptyxis_panes_remove:
 *
 * Removes @tab and gives its space to its sibling. If @tab was the only one,
 * the tree is left empty and the caller is expected to drop it.
 */
void
ptyxis_panes_remove (PtyxisPanes *self,
                     PtyxisTab   *tab)
{
  g_autoptr(PtyxisTab) hold = NULL;
  g_autoptr(GtkWidget) sibling = NULL;
  PtyxisTab *next = NULL;
  GtkWidget *parent;
  GtkWidget *window;
  gboolean had_focus;

  g_return_if_fail (PTYXIS_IS_PANES (self));
  g_return_if_fail (PTYXIS_IS_TAB (tab));
  g_return_if_fail (ptyxis_panes_from_tab (tab) == self);

  hold = g_object_ref (tab);
  had_focus = contains_focus (self);
  release_focus (self);

  parent = gtk_widget_get_parent (GTK_WIDGET (tab));

  if (GTK_IS_PANED (parent))
    {
      GtkPaned *paned = GTK_PANED (parent);
      g_autoptr(GtkWidget) paned_hold = g_object_ref (parent);

      if (gtk_paned_get_start_child (paned) == GTK_WIDGET (tab))
        sibling = g_object_ref (gtk_paned_get_end_child (paned));
      else
        sibling = g_object_ref (gtk_paned_get_start_child (paned));

      next = self->active == tab ? first_tab (sibling) : self->active;

      gtk_paned_set_start_child (paned, NULL);
      gtk_paned_set_end_child (paned, NULL);
      replace_child (self, parent, sibling);
    }
  else
    {
      replace_child (self, GTK_WIDGET (tab), NULL);
    }

  ptyxis_panes_set_active (self, next);

  if (next != NULL && had_focus)
    ptyxis_tab_grab_focus (next);

  if ((window = gtk_widget_get_ancestor (GTK_WIDGET (self), PTYXIS_TYPE_WINDOW)))
    ptyxis_window_panes_changed (PTYXIS_WINDOW (window), self);
}

/**
 * ptyxis_panes_move_focus:
 *
 * Focuses the nearest pane in @direction, preferring the one level with the
 * middle of the active pane.
 */
gboolean
ptyxis_panes_move_focus (PtyxisPanes      *self,
                         GtkDirectionType  direction)
{
  g_autoptr(GPtrArray) tabs = NULL;
  graphene_rect_t from;
  PtyxisTab *best = NULL;
  float best_score = G_MAXFLOAT;

  g_return_val_if_fail (PTYXIS_IS_PANES (self), FALSE);

  if (self->active == NULL ||
      !gtk_widget_compute_bounds (GTK_WIDGET (self->active), GTK_WIDGET (self), &from))
    return FALSE;

  tabs = ptyxis_panes_list_tabs (self);

  for (guint i = 0; i < tabs->len; i++)
    {
      PtyxisTab *tab = g_ptr_array_index (tabs, i);
      gboolean horizontal = direction == GTK_DIR_LEFT || direction == GTK_DIR_RIGHT;
      graphene_rect_t to;
      float gap, middle, start, end, off, score;

      if (tab == self->active ||
          !gtk_widget_compute_bounds (GTK_WIDGET (tab), GTK_WIDGET (self), &to))
        continue;

      if (direction == GTK_DIR_LEFT)
        gap = from.origin.x - (to.origin.x + to.size.width);
      else if (direction == GTK_DIR_RIGHT)
        gap = to.origin.x - (from.origin.x + from.size.width);
      else if (direction == GTK_DIR_UP)
        gap = from.origin.y - (to.origin.y + to.size.height);
      else
        gap = to.origin.y - (from.origin.y + from.size.height);

      if (gap < -1)
        continue;

      if (horizontal)
        {
          middle = from.origin.y + from.size.height / 2;
          start = to.origin.y;
          end = to.origin.y + to.size.height;

          if (end <= from.origin.y || start >= from.origin.y + from.size.height)
            continue;
        }
      else
        {
          middle = from.origin.x + from.size.width / 2;
          start = to.origin.x;
          end = to.origin.x + to.size.width;

          if (end <= from.origin.x || start >= from.origin.x + from.size.width)
            continue;
        }

      off = middle < start ? start - middle : middle > end ? middle - end : 0;
      score = gap * 1000 + off;

      if (score < best_score)
        {
          best_score = score;
          best = tab;
        }
    }

  if (best == NULL)
    return FALSE;

  ptyxis_panes_set_active (self, best);
  ptyxis_tab_grab_focus (best);

  return TRUE;
}

/**
 * ptyxis_panes_get_grid_size:
 *
 * Gets the size, in cells, a single terminal would have if it filled the
 * whole page. New windows and tabs are sized from this rather than from one
 * small pane.
 */
void
ptyxis_panes_get_grid_size (PtyxisPanes *self,
                            guint       *columns,
                            guint       *rows)
{
  VteTerminal *terminal;
  GtkBorder padding;
  GtkBorder margin;
  glong char_width;
  glong char_height;
  int width;
  int height;

  g_return_if_fail (PTYXIS_IS_PANES (self));
  g_return_if_fail (self->active != NULL);

  terminal = VTE_TERMINAL (ptyxis_tab_get_terminal (self->active));
  *columns = vte_terminal_get_column_count (terminal);
  *rows = vte_terminal_get_row_count (terminal);

  if (GTK_WIDGET (self->active) == self->root)
    return;

  G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  {
    GtkStyleContext *style_context = gtk_widget_get_style_context (GTK_WIDGET (terminal));

    gtk_style_context_get_padding (style_context, &padding);
    gtk_style_context_get_margin (style_context, &margin);
  }
  G_GNUC_END_IGNORE_DEPRECATIONS

  char_width = vte_terminal_get_char_width (terminal);
  char_height = vte_terminal_get_char_height (terminal);
  width = gtk_widget_get_width (GTK_WIDGET (self)) - padding.left - padding.right - margin.left - margin.right;
  height = gtk_widget_get_height (GTK_WIDGET (self)) - padding.top - padding.bottom - margin.top - margin.bottom;

  if (char_width > 0 && width >= char_width)
    *columns = width / char_width;
  if (char_height > 0 && height >= char_height)
    *rows = height / char_height;
}
