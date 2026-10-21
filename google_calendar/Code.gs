/**
 * Endpoint read-only para o MadBit32.
 * Configure CALENDAR_DEVICE_KEY em Project Settings > Script properties.
 */
function doGet(e) {
  const expected = PropertiesService.getScriptProperties()
    .getProperty('CALENDAR_DEVICE_KEY');
  const supplied = e && e.parameter ? e.parameter.key : '';
  if (!expected || supplied !== expected) {
    return json_({ error: 'unauthorized' });
  }

  const now = new Date();
  const calendar = CalendarApp.getDefaultCalendar();
  const events = calendar
    .getEventsForDay(now)
    .slice(0, 16)
    .map(function (event) {
      return {
        title: event.getTitle(),
        start: event.getStartTime().getTime(),
        end: event.getEndTime().getTime(),
        time: event.isAllDayEvent()
          ? 'Dia todo'
          : Utilities.formatDate(event.getStartTime(), calendar.getTimeZone(), 'HH:mm'),
        endTime: event.isAllDayEvent()
          ? 'Dia todo'
          : Utilities.formatDate(event.getEndTime(), calendar.getTimeZone(), 'HH:mm'),
        allDay: event.isAllDayEvent()
      };
    });

  return json_({ ok: true, version: 3, events: events });
}

// Execute uma vez no editor para conceder ao script acesso de leitura à agenda.
function authorizeCalendar() {
  return CalendarApp.getDefaultCalendar().getName();
}

function json_(value) {
  return ContentService.createTextOutput(JSON.stringify(value))
    .setMimeType(ContentService.MimeType.JSON);
}
