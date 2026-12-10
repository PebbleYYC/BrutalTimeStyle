// Clay settings page for BrutalTimeStyle.
// Every item here maps to a message key in package.json and is read in
// src/c/messaging.c. Defaults must match set_defaults() in src/c/settings.c.

var WIDGETS = [
  { label: 'Empty',                value: '0'  },
  { label: 'Date',                 value: '1'  },
  { label: 'Battery Meter',        value: '2'  },
  { label: 'Current Weather',      value: '7'  },
  { label: 'Weather Forecast',     value: '8'  },
  { label: 'UV Index',             value: '13' },
  { label: 'Bluetooth Disconnect', value: '3'  },
  { label: 'Week Number',          value: '9'  },
  { label: 'Seconds',              value: '5'  },
  { label: 'Alternate Time Zone',  value: '6'  },
  { label: 'Swatch .beat',         value: '14' },
  { label: 'Step Counter',         value: '10' },
  { label: 'Sleep Timer',          value: '11' },
  { label: 'Heart Rate',           value: '12' }
];

// order must match the LANGUAGE_* ids in src/c/languages.h
var LANGUAGES = [
  'English', 'Français', 'Deutsch', 'Español', 'Italiano', 'Nederlands',
  'Türkçe', 'Čeština', 'Português', 'Ελληνικά', 'Svenska', 'Polski',
  'Slovenčina', 'Tiếng Việt', 'Română', 'Català', 'Norsk', 'Русский',
  'Eesti', 'Euskara', 'Suomi', 'Dansk', 'Lietuvių', 'Slovenščina',
  'Magyar', 'Hrvatski', 'Gaeilge', 'Latviešu', 'Srpski', '中文',
  'Bahasa Indonesia', 'Українська', 'Cymraeg', 'Galego', '日本語', '한국어',
  'עברית'
].map(function(name, i) { return { label: name, value: String(i) }; });

var UTC_OFFSETS = [];
for (var h = -12; h <= 14; h++) {
  UTC_OFFSETS.push({ label: 'UTC' + (h < 0 ? '−' + (-h) : '+' + h), value: String(h) });
}

function widgetSelect(key, label, def, extra) {
  var item = {
    type: 'select',
    messageKey: key,
    label: label,
    defaultValue: def,
    options: WIDGETS
  };
  for (var k in extra) { item[k] = extra[k]; }
  return item;
}

module.exports = [
  {
    type: 'heading',
    defaultValue: 'BrutalTimeStyle'
  },
  {
    type: 'text',
    defaultValue: 'Brutal\'s clock with Time Style\'s sidebar.'
  },

  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Clock' },
      {
        type: 'color',
        messageKey: 'SettingColorTime',
        label: 'Time color',
        defaultValue: '000000'
      },
      {
        type: 'color',
        messageKey: 'SettingColorBG',
        label: 'Background color',
        defaultValue: 'FFFFFF'
      },
      {
        type: 'select',
        messageKey: 'SettingLeadingZero',
        label: 'Leading zero on hours',
        description: 'For hours before 10. "Shadow only" is the original Brutal look.',
        defaultValue: '0',
        options: [
          { label: 'Shadow only', value: '0' },
          { label: 'Show',        value: '1' },
          { label: 'Hide',        value: '2' }
        ]
      },
      {
        type: 'slider',
        messageKey: 'SettingShadow',
        label: 'Shadow strength',
        description: 'Dithered shadow behind the digits. 0 turns it off; 4, 8 and 16 give the most even pattern.',
        defaultValue: 16,
        min: 0,
        max: 128,
        step: 4
      }
    ]
  },

  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Sidebar' },
      {
        type: 'color',
        messageKey: 'SettingColorSidebar',
        label: 'Sidebar color',
        defaultValue: '000000'
      },
      {
        type: 'color',
        messageKey: 'SettingSidebarTextColor',
        label: 'Sidebar text color',
        defaultValue: 'FFFFFF'
      },
      {
        type: 'radiogroup',
        messageKey: 'SettingSidebarOnLeft',
        label: 'Sidebar position',
        defaultValue: '0',
        options: [
          { label: 'Right', value: '0' },
          { label: 'Left',  value: '1' }
        ]
      },
      {
        type: 'toggle',
        messageKey: 'SettingUseLargeFonts',
        label: 'Large sidebar text',
        defaultValue: false
      },
      widgetSelect('SettingWidget0ID', 'Top widget', '1'),
      widgetSelect('SettingWidget1ID', 'Second widget', '7'),
      widgetSelect('SettingWidget2ID', 'Third widget', '10'),
      widgetSelect('SettingWidget3ID', 'Bottom widget', '0', { capabilities: ['PLATFORM_EMERY'] }),
      {
        type: 'select',
        messageKey: 'SettingLanguageID',
        label: 'Date language',
        defaultValue: '0',
        options: LANGUAGES
      }
    ]
  },

  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Widget options' },
      {
        type: 'toggle',
        messageKey: 'SettingDisconnectIcon',
        label: 'Show icon when phone disconnects',
        description: 'Temporarily takes over an empty or weather slot.',
        defaultValue: true
      },
      {
        type: 'toggle',
        messageKey: 'SettingDisableAutobattery',
        label: 'Hide automatic battery warning',
        description: 'Normally the battery appears when charging or below 10%, unless the Battery Meter widget is already on the sidebar.',
        defaultValue: false
      },
      {
        type: 'toggle',
        messageKey: 'SettingShowBatteryPct',
        label: 'Battery: show percentage',
        defaultValue: true
      },
      {
        type: 'select',
        messageKey: 'SettingSeconds',
        label: 'Seconds widget',
        description: 'Updating every second uses more battery. The shake options only tick for a while after you flick your wrist.',
        defaultValue: '-1',
        options: [
          { label: 'Every second',              value: '-1' },
          { label: 'After shake, for 5 sec',    value: '5'  },
          { label: 'After shake, for 10 sec',   value: '10' },
          { label: 'After shake, for 30 sec',   value: '30' },
          { label: 'After shake, for 1 min',    value: '60' }
        ]
      },
      {
        type: 'input',
        messageKey: 'SettingAltClockName',
        label: 'Alternate time zone: label',
        description: 'Up to 5 characters, e.g. UTC or TYO.',
        defaultValue: 'ALT',
        attributes: { maxlength: 5 }
      },
      {
        type: 'select',
        messageKey: 'SettingAltClockOffset',
        label: 'Alternate time zone: offset',
        defaultValue: '0',
        options: UTC_OFFSETS
      },
      {
        type: 'toggle',
        messageKey: 'SettingHealthUseDistance',
        label: 'Steps: show distance instead',
        defaultValue: false,
        capabilities: ['HEALTH']
      },
      {
        type: 'input',
        messageKey: 'SettingDecimalSep',
        label: 'Steps: decimal separator',
        defaultValue: '.',
        attributes: { maxlength: 1 },
        capabilities: ['HEALTH']
      },
      {
        type: 'toggle',
        messageKey: 'SettingHealthUseRestfulSleep',
        label: 'Sleep: count restful sleep only',
        defaultValue: false,
        capabilities: ['HEALTH']
      }
    ]
  },

  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Weather' },
      {
        type: 'text',
        defaultValue: 'Only fetched when a weather or UV widget is on the sidebar.'
      },
      {
        type: 'radiogroup',
        messageKey: 'SettingUseMetric',
        label: 'Temperature units',
        defaultValue: '0',
        options: [
          { label: 'Fahrenheit', value: '0' },
          { label: 'Celsius',    value: '1' }
        ]
      },
      {
        type: 'input',
        messageKey: 'SettingWeatherLoc',
        label: 'Location',
        description: 'Leave empty to use your phone\'s GPS, or enter a city name or "latitude,longitude".',
        defaultValue: '',
        attributes: { placeholder: 'Use GPS' }
      }
    ]
  },

  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Vibrations' },
      {
        type: 'toggle',
        messageKey: 'SettingBluetoothVibe',
        label: 'Vibrate when phone disconnects',
        defaultValue: false
      },
      {
        type: 'select',
        messageKey: 'SettingHourlyVibe',
        label: 'Time vibration',
        defaultValue: '0',
        options: [
          { label: 'Off',                       value: '0' },
          { label: 'Every hour',                value: '1' },
          { label: 'Every hour and half-hour',  value: '2' }
        ]
      }
    ]
  },

  {
    type: 'submit',
    defaultValue: 'Save'
  }
];
