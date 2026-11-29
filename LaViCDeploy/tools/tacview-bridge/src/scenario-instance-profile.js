const PROFILE_RULES = [
  {
    matcher: /^红方-uav\d+-ft-?7b-\d+(?:-副本.*)?$/i,
    type: 'Weapon+Bomb',
    shape: 'Bomb.GBU-12.obj'
  },
  {
    matcher: /^红方-j-?16-\d+-(?:雷霆-?2|lt-?2)-\d+(?:-副本.*)?$/i,
    type: 'Weapon+Bomb',
    shape: 'Bomb.GBU-12.obj'
  },
  {
    matcher: /^红方-j-?16-\d+-(?:鹰击-?91|yj-?91)-\d+(?:-副本.*)?$/i,
    type: 'Weapon+Missile',
    shape: 'Missile.AGM-65.obj'
  },
  {
    matcher: /^蓝方-m901-\d+-mim-?104d-\d+(?:-副本.*)?$/i,
    type: 'Weapon+Missile',
    shape: 'Missile.AGM-65.obj'
  },
  {
    matcher: /^蓝方-捷羚-\d+-tc-?1-\d+(?:-副本.*)?$/i,
    type: 'Weapon+Missile',
    shape: 'Missile.AGM-65.obj'
  },
  {
    matcher: /^红方-j-?16-\d+(?:-副本.*)?$/i,
    type: 'Air+FixedWing',
    shape: 'FixedWing.Su-30.obj'
  },
  {
    matcher: /^红方-uav\d+-(?:电子侦察压制|攻击无人机)(?:-副本.*)?$/i,
    type: 'Air+FixedWing',
    shape: 'FixedWing.MQ-9.obj'
  },
  {
    matcher: /^蓝方-幻影-?2000-\d+(?:-副本.*)?$/i,
    type: 'Air+FixedWing',
    shape: 'FixedWing.J-10.obj'
  },
  {
    matcher: /^蓝方-爱国者-an-?mpq-?65-\d+(?:-副本.*)?$/i,
    type: 'Ground+Vehicle',
    shape: 'Vehicle.Truck.BM-21.obj'
  },
  {
    matcher: /^蓝方-爱国者-ecs-\d+(?:-副本.*)?$/i,
    type: 'Ground+Vehicle',
    shape: 'Vehicle.Car.Humvee.obj'
  },
  {
    matcher: /^蓝方-爱国者-epp-\d+(?:-副本.*)?$/i,
    type: 'Ground+Vehicle',
    shape: 'Vehicle.Car.Humvee.obj'
  },
  {
    matcher: /^蓝方-捷羚-humvee-\d+(?:-副本.*)?$/i,
    type: 'Ground+Vehicle',
    shape: 'Vehicle.Car.Humvee.obj'
  },
  {
    matcher: /^蓝方-m167-\d+(?:-副本.*)?$/i,
    type: 'Ground+Vehicle',
    shape: 'Vehicle.APC.BTR-80.obj'
  },
  {
    matcher: /^蓝方-爱国者-m901-\d+(?:-副本.*)?$/i,
    type: 'Ground+Vehicle',
    shape: 'Vehicle.Truck.BM-21.obj'
  },
  {
    matcher: /^红方-.+机场塔台(?:-副本.*)?$/i,
    type: 'Ground+Static+Building',
    shape: ''
  }
];

function cleanInstanceName(value) {
  return String(value ?? '')
    .replace(/[\r\n,]+/g, ' ')
    .replace(/\s+/g, ' ')
    .trim();
}

function normalizeInstanceName(value) {
  return cleanInstanceName(value)
    .normalize('NFKC')
    .replace(/[‐‑‒–—−]/g, '-')
    .replace(/[_\s]+/g, '-')
    .replace(/-+/g, '-')
    .toLowerCase();
}

export function buildScenarioInstanceDisplayName(instanceName) {
  return cleanInstanceName(instanceName)
    .normalize('NFKC')
    .replace(/[‐‑‒–—−]/g, '-')
    .replace(/^红方(?=-|$)/, 'Red')
    .replace(/^蓝方(?=-|$)/, 'Blue')
    .replace(/电子侦察压制/g, 'EW-Recon-Jamming')
    .replace(/攻击无人机/g, 'Strike-UAV')
    .replace(/龙田机场塔台/g, 'Longtian-Control-Tower')
    .replace(/爱国者/g, 'Patriot')
    .replace(/捷羚/g, 'JieLing')
    .replace(/幻影/g, 'Mirage')
    .replace(/雷霆/g, 'LT')
    .replace(/鹰击/g, 'YJ')
    .replace(/副本/g, 'Copy')
    .replace(/[^\x20-\x7e]/g, '')
    .replace(/[_\s]+/g, '-')
    .replace(/-+/g, '-')
    .replace(/^-|-$/g, '');
}

export function matchScenarioInstanceProfile(instanceName) {
  const normalized = normalizeInstanceName(instanceName);
  if (!normalized) return null;

  for (const rule of PROFILE_RULES) {
    if (rule.matcher.test(normalized)) {
      return { type: rule.type, shape: rule.shape };
    }
  }
  return null;
}

export function selectScenarioInstanceMetadata(value, fallback) {
  const displayName = cleanInstanceName(value?.instanceName);
  const profile = matchScenarioInstanceProfile(displayName);
  if (!profile) return fallback;

  return {
    ...fallback,
    name: displayName,
    label: displayName,
    displayName: buildScenarioInstanceDisplayName(displayName),
    type: profile.type,
    shape: profile.shape
  };
}
