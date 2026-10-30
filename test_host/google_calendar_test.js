const assert = require('assert');
const fs = require('fs');
const vm = require('vm');

const TODAY = '2025-02-03';
const NOW = Date.parse(TODAY + 'T12:00:00Z');

class FixedDate extends Date {
  constructor(...args) {
    super(...(args.length ? args : [NOW]));
  }
}

function makeEvent(title, start, end, allDay = false) {
  const startTime = new Date(start);
  const endTime = new Date(end);
  return {
    getTitle: () => title,
    getStartTime: () => startTime,
    getEndTime: () => endTime,
    isAllDayEvent: () => allDay
  };
}

function makeCalendar(name, events) {
  return {
    name,
    getName: () => name,
    getTimeZone: () => 'UTC',
    getEvents: (start, end) => events.filter(event =>
      event.getStartTime() < end && event.getEndTime() > start)
  };
}

function formatDate(date, format) {
  const value = new Date(date);
  const pad = number => String(number).padStart(2, '0');
  if (format === 'yyyy-MM-dd') {
    return `${value.getUTCFullYear()}-${pad(value.getUTCMonth() + 1)}-${pad(value.getUTCDate())}`;
  }
  if (format === 'HH:mm') {
    return `${pad(value.getUTCHours())}:${pad(value.getUTCMinutes())}`;
  }
  throw new Error(`Formato inesperado: ${format}`);
}

const primaryEvents = Array.from({ length: 17 }, (_, index) => {
  const start = Date.parse(`${TODAY}T10:${String(index).padStart(2, '0')}:00Z`);
  return makeEvent(`Principal ${index + 1}`, start, start + 15 * 60000);
});
const sharedEvents = [makeEvent(
  'Compromisso da família',
  `${TODAY}T09:30:00Z`,
  `${TODAY}T10:00:00Z`
)];
const primary = makeCalendar('Principal', primaryEvents);
const family = makeCalendar('Família', sharedEvents);
const calendars = [primary, family];

const context = {
  Date: FixedDate,
  PropertiesService: {
    getScriptProperties: () => ({ getProperty: () => 'test-key' })
  },
  CalendarApp: {
    getDefaultCalendar: () => primary,
    getAllCalendars: () => calendars
  },
  Utilities: {
    parseDate: value => new Date(`${value}T00:00:00Z`),
    formatDate: (date, _timeZone, format) => formatDate(date, format)
  },
  ContentService: {
    MimeType: { JSON: 'application/json' },
    createTextOutput: content => ({
      content,
      setMimeType() { return this; }
    })
  }
};

vm.runInNewContext(
  fs.readFileSync('google_calendar/Code.gs', 'utf8'), context,
  { filename: 'google_calendar/Code.gs' }
);

function get(parameters = {}) {
  return JSON.parse(context.doGet({
    parameter: { key: 'test-key', ...parameters }
  }).content);
}

const daily = get();
assert.strictEqual(daily.version, 3);
assert.strictEqual(daily.events.length, 16);
assert.strictEqual(daily.events[0].title, 'Compromisso da família');
assert(daily.events.some(event => event.title === 'Principal 1'));
assert(!daily.events.some(event => event.title === 'Principal 17'));

const selectedDay = get({ date: TODAY });
assert.strictEqual(selectedDay.version, 4);
assert.strictEqual(selectedDay.count, 18);
assert.strictEqual(selectedDay.events.length, 16);
assert.strictEqual(selectedDay.events[0].title, 'Compromisso da família');

const month = get({ month: '2025-02' });
assert.strictEqual(month.version, 4);
assert.deepStrictEqual(JSON.parse(JSON.stringify(month.days)), [
  { day: 3, count: 18 }
]);

assert.strictEqual(context.authorizeCalendar(), 2);
assert.deepStrictEqual(
  JSON.parse(context.doGet({ parameter: { key: 'wrong' } }).content),
  { error: 'unauthorized' }
);

process.stdout.write('Google Calendar: agendas compartilhadas incluídas nos três modos.\n');
