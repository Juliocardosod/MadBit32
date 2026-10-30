/**
 * Endpoint read-only para o MadBit32.
 * Configure CALENDAR_DEVICE_KEY em Project Settings > Script properties.
 * As consultas incluem todas as agendas próprias ou inscritas da conta.
 * A consulta sem date/month mantém a API v3 usada pelos lembretes existentes.
 */
function doGet(e) {
  const expected = PropertiesService.getScriptProperties()
    .getProperty('CALENDAR_DEVICE_KEY');
  const parameters = e && e.parameter ? e.parameter : {};
  const supplied = parameters.key || '';
  if (!expected || supplied !== expected) {
    return json_({ error: 'unauthorized' });
  }

  if (parameters.date && parameters.month) {
    return json_({ ok: false, version: 4, error: 'use_date_or_month' });
  }

  const calendar = CalendarApp.getDefaultCalendar();
  const timeZone = calendar.getTimeZone();
  const calendars = CalendarApp.getAllCalendars();
  if (parameters.date) {
    return eventsForDate_(calendars, parameters.date, timeZone);
  }
  if (parameters.month) {
    return eventDaysForMonth_(calendars, parameters.month, timeZone);
  }

  const today = Utilities.formatDate(new Date(), timeZone, 'yyyy-MM-dd');
  const range = calendarDayRange_(today, timeZone);
  const events = range
    ? eventsForRange_(calendars, range.start, range.end)
    : [];
  return json_({
    ok: true,
    version: 3,
    events: serializeEvents_(events.slice(0, 16), timeZone)
  });
}

function eventsForDate_(calendars, value, timeZone) {
  const range = calendarDayRange_(value, timeZone);
  if (!range) {
    return json_({ ok: false, version: 4, error: 'invalid_date' });
  }
  const events = eventsForRange_(calendars, range.start, range.end);
  return json_({
    ok: true,
    version: 4,
    mode: 'day',
    date: value,
    count: events.length,
    events: serializeEvents_(events.slice(0, 16), timeZone)
  });
}

function eventDaysForMonth_(calendars, value, timeZone) {
  const match = /^(\d{4})-(\d{2})$/.exec(value);
  if (!match) {
    return json_({ ok: false, version: 4, error: 'invalid_month' });
  }
  const year = Number(match[1]);
  const month = Number(match[2]);
  if (year < 1970 || year > 9998 || month < 1 || month > 12) {
    return json_({ ok: false, version: 4, error: 'invalid_month' });
  }

  const monthKey = value;
  const firstDay = parseCalendarDate_(monthKey + '-01', timeZone);
  const nextYear = month === 12 ? year + 1 : year;
  const nextMonth = month === 12 ? 1 : month + 1;
  const nextMonthKey = pad4_(nextYear) + '-' + pad2_(nextMonth);
  const monthEnd = parseCalendarDate_(nextMonthKey + '-01', timeZone);
  if (!firstDay || !monthEnd) {
    return json_({ ok: false, version: 4, error: 'invalid_month' });
  }

  // One query per calendar; events spanning midnight count on every day they
  // overlap, including all-day events and events from shared calendars.
  const events = eventsForRange_(calendars, firstDay, monthEnd);
  const days = [];
  const numberOfDays = new Date(Date.UTC(year, month, 0)).getUTCDate();
  for (let day = 1; day <= numberOfDays; ++day) {
    const dateKey = monthKey + '-' + pad2_(day);
    const dayStart = parseCalendarDate_(dateKey, timeZone);
    const dayEnd = day === numberOfDays
      ? monthEnd
      : parseCalendarDate_(monthKey + '-' + pad2_(day + 1), timeZone);
    if (!dayStart || !dayEnd) continue;

    const startMs = dayStart.getTime();
    const endMs = dayEnd.getTime();
    let count = 0;
    for (let i = 0; i < events.length; ++i) {
      if (events[i].getStartTime().getTime() < endMs &&
          events[i].getEndTime().getTime() > startMs) {
        ++count;
      }
    }
    if (count) days.push({ day: day, count: count });
  }

  return json_({ ok: true, version: 4, mode: 'month', month: monthKey, days: days });
}

function calendarDayRange_(value, timeZone) {
  const start = parseCalendarDate_(value, timeZone);
  if (!start) return null;
  const nextDate = nextDateKey_(value);
  const end = parseCalendarDate_(nextDate, timeZone);
  return end ? { start: start, end: end } : null;
}

function eventsForRange_(calendars, start, end) {
  const events = [];
  for (let i = 0; i < calendars.length; ++i) {
    const calendarEvents = calendars[i].getEvents(start, end);
    for (let j = 0; j < calendarEvents.length; ++j) {
      events.push(calendarEvents[j]);
    }
  }
  events.sort(function (left, right) {
    const startDifference = left.getStartTime().getTime() -
      right.getStartTime().getTime();
    if (startDifference) return startDifference;
    return left.getEndTime().getTime() - right.getEndTime().getTime();
  });
  return events;
}

function serializeEvents_(events, timeZone) {
  return events.map(function (event) {
    return {
      title: event.getTitle(),
      start: event.getStartTime().getTime(),
      end: event.getEndTime().getTime(),
      time: event.isAllDayEvent()
        ? 'Dia todo'
        : Utilities.formatDate(event.getStartTime(), timeZone, 'HH:mm'),
      endTime: event.isAllDayEvent()
        ? 'Dia todo'
        : Utilities.formatDate(event.getEndTime(), timeZone, 'HH:mm'),
      allDay: event.isAllDayEvent()
    };
  });
}

function parseCalendarDate_(value, timeZone) {
  if (!/^\d{4}-\d{2}-\d{2}$/.test(value)) return null;
  try {
    const date = Utilities.parseDate(value, timeZone, 'yyyy-MM-dd');
    return Utilities.formatDate(date, timeZone, 'yyyy-MM-dd') === value
      ? date : null;
  } catch (error) {
    return null;
  }
}

function nextDateKey_(value) {
  const match = /^(\d{4})-(\d{2})-(\d{2})$/.exec(value);
  if (!match) return '';
  const next = new Date(Date.UTC(
    Number(match[1]), Number(match[2]) - 1, Number(match[3]) + 1));
  return Utilities.formatDate(next, 'UTC', 'yyyy-MM-dd');
}

function pad2_(value) {
  return ('0' + value).slice(-2);
}

function pad4_(value) {
  return ('000' + value).slice(-4);
}

// Execute uma vez no editor para conceder ao script acesso de leitura às agendas.
function authorizeCalendar() {
  return CalendarApp.getAllCalendars().length;
}

function json_(value) {
  return ContentService.createTextOutput(JSON.stringify(value))
    .setMimeType(ContentService.MimeType.JSON);
}
