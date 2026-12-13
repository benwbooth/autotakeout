#include "ben_common.hpp"

El ui_sub_views__qml_sub_view(const AutotakeoutController& ctl, int64_t scroll_y, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_sub_views__qml_sub_view", "src/ui_sub_views.ben", 10);
  BEN_TRACE_LINE(11);
  if ((ctl.active_page == ben::String("log"))) {
    return ui_log_view__qml_log_view(ctl, scroll_y, th);
  }
  BEN_TRACE_LINE(13);
  if ((ctl.active_page == ben::String("snapshots"))) {
    return ui_snapshots_view__qml_snapshots_view(ctl, scroll_y, th);
  }
  BEN_TRACE_LINE(15);
  if ((ctl.active_page == ben::String("reminder"))) {
    return ui_reminder_view__qml_reminder_view(ctl, scroll_y, th);
  }
  BEN_TRACE_LINE(17);
  return ui_config_view__qml_config_view(ctl, scroll_y, th);
}

