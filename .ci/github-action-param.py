#!/usr/bin/python3

import argparse
import json
from typing import TypedDict

class SatGroup(TypedDict):
  name: str
  items: list[dict[str, str]]
  pattern: str
  dict: str

#########
# param #
#########

parser = argparse.ArgumentParser()
parser.add_argument('--ref-type')
parser.add_argument('--ref-name')
args = parser.parse_args()

#########
# basic #
#########

all_branch = [
  'next', 'next+emutls', 'current',
  '16', '16+emutls', '15', '14', '13',
]

common_profile = [
  '64-mcf', '64-win32', '64-ucrt', '64-msvcrt',
  '32-mcf', '32-win32', '32-ucrt', '32-msvcrt',

  # profile variants for micro architectures
  '64_v2-mcf', '64_v2-win32', '64_v2-ucrt', '64_v2-msvcrt',
]
all_old_profile = [
  '64-ucrt_ws2003',                         '64-msvcrt_ws2003',
  '32-ucrt_winxp',     '32-ucrt_win2000',   '32-msvcrt_win2000',
  '32_686-ucrt_win98',                      '32_686-msvcrt_win98',
  '32_486-ucrt_win98', '32_486-ucrt_win95', '32_486-msvcrt_win98',
                                            '32_386-msvcrt_win95',
]
release_old_profile = [
  '32-ucrt_win2000',   '32-msvcrt_win2000',
  '32_686-ucrt_win98', '32_686-msvcrt_win98',
                       '32_486-msvcrt_win98',
]
beyond_profile = [
  # u8crt
  '64-u8crt', '32-u8crt',

  # optimization level
  '64-ucrt_og', '64-ucrt_o1', '64-ucrt_oz', '64-ucrt_os', '64-ucrt_o3',
]

##################
# branch subsets #
##################

"""
MinGW Lite has experienced 2 major changes and was divided into 3 eras:
- era 3: 17+, MinGW Lite switches to UCRT
- era 2: 16, GCC supports to native TLS, MinGW Lite switches to UTF-8 thunk
- era 1: 13-15, emulated TLS, UTF-8 thunk
"""

b__dev = ['next', 'next+emutls', 'current']
b__rel = ['16', '16+emutls', '15', '14', '13']

# the ucrt era (MinGW Lite UCRT migration)
b__3__std = ['next', 'current']
b__3__emutls: list[str] = ['next+emutls']
b__3 = b__3__std + b__3__emutls

# the tls era (GCC native TLS, baseline Vista)
b__2__std = ['16']
b__2__emutls = ['16+emutls']
b__2 = b__2__std + b__2__emutls

# the pre-tls era
b__1 = ['15', '14', '13']

b__all__std = b__3__std + b__2__std + b__1

b__3plus = b__3

b__2plus__std = b__3__std + b__2__std
b__2plus__emutls = b__3__emutls + b__2__emutls
b__2plus = b__2plus__std + b__2plus__emutls

b__2minus__std = b__2__std + b__1
b__2minus = b__2minus__std + b__2__emutls

#############
# configure #
#############

exclude_profile_branch = [
  *( # UCRT migration - new branch
    {'profile': p, 'branch': b}
    for p in [
      '64_v2-msvcrt', # 64-msvcrt, 32-msvcrt intentionally kept
      '64-msvcrt_ws2003', '32-msvcrt_win2000',
      '32-ucrt_winxp', # extended to win2000
      '32_686-msvcrt_win98',
      '32_486-msvcrt_win98',
      '32_386-msvcrt_win95',
    ]
    for b in b__3plus
  ),
  *( # UCRT migration - old branch
    {'profile': p, 'branch': b}
    for p in [
      '32-ucrt_win2000',
      '32_686-ucrt_win98',
      '32_486-ucrt_win98', '32_486-ucrt_win95',
    ]
    for b in b__2minus
  ),
  *( # Win32 thread removal
    {'profile': p, 'branch': b}
    for p in [
      '64-win32',
      '32-win32',
      '64_v2-win32',
    ]
    for b in b__3plus
  ),
  *( # native TLS
    {'profile': p, 'branch': b}
    for p in [
      '32_486-ucrt_win95',
      '32_386-msvcrt_win95',
    ]
    for b in b__2plus__std
  ),
  *( # baseline Vista
    {'profile': p, 'branch': b}
    # 32-msvcrt_win2000 was initially added because gcc was mislead by Microsoft docs
    # and its UTF-8 manifest was not compatible with Windows XP.
    # Windows 2000 is the first NT version that guarantees SSE support,
    # and is so close to Windows XP, so we support it without difficulty.

    # 32-msvcrt_win2000 was deprecated since we fixed the manifest conformance.
    # Windows XP was the oldest NT version supported by upstream at that time,
    # so we set it as the new baseline (more specifically, thunk-free).
    # 32-msvcrt_win2000 was planned to be removed in branch 16.

    # as GCC 16 introduces native TLS, and some newer APIs are called by standard library,
    # the baseline is raised to Windows Vista. Windows XP is still supported for its usage.
    # for the same reason we initially supported Windows 2000, 32-msvcrt_win2000 is de-deprecated.
    for p in [
      '64-ucrt_ws2003', '64-msvcrt_ws2003',
      '32-ucrt_winxp',
    ]
    for b in b__1
  ),
  *( # emutls
    {'profile': f'{bit}-{abi}', 'branch': b}
    for bit in ['64', '32', '64_v2']
    for abi in ['mcf', 'win32', 'ucrt', 'msvcrt']
    for b in b__2plus__emutls
  ),
  *( # u8crt (dev only)
    {'profile': p, 'branch': b}
    for p in ['64-u8crt', '32-u8crt']
    for b in b__rel
  ),
  *( # optimization level (dev only)
    {'profile': p, 'branch': b}
    for p in ['64-ucrt_og', '64-ucrt_o1', '64-ucrt_oz', '64-ucrt_os', '64-ucrt_o3']
    for b in b__rel
  ),
]

alt_branch = ['current']
alt_profile = ['64-mcf']
alt_osrel = [
  'archlinux',
  'debian13', 'debian12',
  'ubuntu2604',
  'alpine324',
]

sat_group: list[SatGroup] = [
  {
    'name': '64-nt61',
    'items': [{'profile': '64-mcf', 'branch': b} for b in b__all__std],
    'pattern': 'mingw64-mcf-*',
    'dict': '1024m',
  },
  {
    'name': '64_v2-nt61',
    'items': [{'profile': '64_v2-mcf', 'branch': b} for b in b__all__std],
    'pattern': 'mingw64_v2-mcf-*',
    'dict': '1024m',
  },
  {
    'name': '32-nt61',
    'items': [{'profile': '32-mcf', 'branch': b} for b in b__all__std],
    'pattern': 'mingw32-mcf-*',
    # 32-bit limited address space
    'dict': '512m',
  },
  {
    'name': '64-nt60',
    'items': [
      *({'profile': '64-win32',  'branch': b} for b in b__2minus__std),
      *({'profile': '64-ucrt',   'branch': b} for b in b__2plus__std),
      *({'profile': '64-msvcrt', 'branch': b} for b in b__2plus__std),
    ],
    'pattern': '{mingw64-win32-*,mingw64-ucrt-*,mingw64-msvcrt-*}',
    'dict': '1024m',
  },
  {
    'name': '64_v2-nt60',
    'items': [
      *({'profile': '64_v2-win32',  'branch': b} for b in b__2minus__std),
      *({'profile': '64_v2-ucrt',   'branch': b} for b in b__2plus__std),
      *({'profile': '64_v2-msvcrt', 'branch': b} for b in b__2__std),
    ],
    'pattern': '{mingw64_v2-win32-*,mingw64_v2-ucrt-*,mingw64_v2-msvcrt-*}',
    'dict': '1024m',
  },
  {
    'name': '32-nt60',
    'items': [
      *({'profile': '32-win32',  'branch': b} for b in b__2minus__std),
      *({'profile': '32-ucrt',   'branch': b} for b in b__2plus__std),
      *({'profile': '32-msvcrt', 'branch': b} for b in b__2plus__std),
    ],
    'pattern': '{mingw32-win32-*,mingw32-ucrt-*,mingw32-msvcrt-*}',
    # 32-bit limited address space
    'dict': '512m',
  },
  {
    'name': '64-nt52',
    'items': [
      *({'profile': '64-ucrt',          'branch': b} for b in b__1),
      *({'profile': '64-msvcrt',        'branch': b} for b in b__1),
      *({'profile': '64-ucrt_ws2003',   'branch': b} for b in b__2plus),
      *({'profile': '64-msvcrt_ws2003', 'branch': b} for b in b__2),
    ],
    'pattern': '{mingw64-ucrt-*,mingw64-msvcrt-*,mingw64-ucrt_ws2003-*,mingw64-msvcrt_ws2003-*}',
    'dict': '1024m',
  },
  {
    'name': '64_v2-nt52',
    'items': [
      *({'profile': '64_v2-ucrt',   'branch': b} for b in b__1),
      *({'profile': '64_v2-msvcrt', 'branch': b} for b in b__1),
    ],
    'pattern': '{mingw64_v2-ucrt-*,mingw64_v2-msvcrt-*}',
    'dict': '1024m',
  },
  {
    'name': '32-nt51',
    'items': [
      *({'profile': '32-ucrt',       'branch': b} for b in b__1),
      *({'profile': '32-msvcrt',     'branch': b} for b in b__1),
      *({'profile': '32-ucrt_winxp', 'branch': b} for b in b__2), # extended to win2000
    ],
    'pattern': '{mingw32-ucrt-*,mingw32-msvcrt-*,mingw32-ucrt_winxp-*}',
    # 32-bit limited address space
    'dict': '512m',
  },
  {
    'name': '32-nt50',
    'items': [
      *({'profile': '32-ucrt_win2000',   'branch': b} for b in b__3),
      *({'profile': '32-msvcrt_win2000', 'branch': b} for b in b__2minus),
    ],
    'pattern': '{mingw32-ucrt_win2000-*,mingw32-msvcrt_win2000-*}',
    # 32-bit limited address space
    'dict': '512m',
  },
  {
    'name': '32_686-410',
    'items': [
      *({'profile': '32_686-ucrt_win98',   'branch': b} for b in b__3),
      *({'profile': '32_686-msvcrt_win98', 'branch': b} for b in b__2minus),
    ],
    'pattern': '{mingw32_686-ucrt_win98-*,mingw32_686-msvcrt_win98-*}',
    # 9x limited memory
    'dict': '128m',
  },
  {
    'name': '32_486-410',
    'items': [
      *({'profile': '32_486-ucrt_win98',   'branch': b} for b in b__3),
      *({'profile': '32_486-msvcrt_win98', 'branch': b} for b in b__2minus),
    ],
    'pattern': '{mingw32_486-ucrt_win98-*,mingw32_486-msvcrt_win98-*}',
    # 9x limited memory
    'dict': '128m',
  },
  {
    'name': '32_486-400',
    'items': [{'profile': '32_486-ucrt_win95', 'branch': b} for b in b__3__emutls],
    'pattern': 'mingw32_486-ucrt_win95-*',
    # 9x limited memory
    'dict': '128m',
  },
  {
    'name': '32_386-400',
    'items': [{'profile': '32_386-msvcrt_win95', 'branch': b} for b in b__1 + b__2__emutls],
    'pattern': 'mingw32_386-msvcrt_win95-*',
    # 9x limited memory
    'dict': '128m',
  },
  {
    'name': '-u8crt',
    'items': [
      *({'profile': '64-u8crt', 'branch': b} for b in b__dev),
      *({'profile': '32-u8crt', 'branch': b} for b in b__dev),
    ],
    'pattern': 'mingw*-u8crt-*',
    # 32-bit limited address space
    'dict': '512m',
  },
  {
    'name': '-optimize',
    'items': [
      *({'profile': '64-ucrt_og', 'branch': b} for b in b__dev),
      *({'profile': '64-ucrt_o1', 'branch': b} for b in b__dev),
      *({'profile': '64-ucrt_oz', 'branch': b} for b in b__dev),
      *({'profile': '64-ucrt_os', 'branch': b} for b in b__dev),
      *({'profile': '64-ucrt_o3', 'branch': b} for b in b__dev),
    ],
    'pattern': 'mingw64-ucrt_o*-*',
    'dict': '1024m',
  },
]

###########
# checker #
###########

sat_group_repr = [
  {
    'name': g['name'],
    'items': json.dumps(g['items']),
    'pattern': g['pattern'],
    'dict': g['dict'],
  } for g in sat_group
]

def check_sat_coverage():
  sat_expected = {
    (p, b)
    for p in common_profile + all_old_profile + beyond_profile
    for b in all_branch
    if {'profile': p, 'branch': b} not in exclude_profile_branch
  }

  sat_covered: set[tuple[str, str]] = set()
  for g in sat_group:
    for item in g['items']:
        p = (item['profile'], item['branch'])
        assert p not in sat_covered, f'duplicate SAT entry: {p}'
        sat_covered.add(p)

  assert sat_covered == sat_expected, (
    f'SAT coverage mismatch:\n'
    f'  missing: {sat_expected - sat_covered}\n'
    f'  extra:   {sat_covered - sat_expected}'
  )
check_sat_coverage()

#############
# generator #
#############

if args.ref_type == 'tag':
  base = args.ref_name.split('-')[0]
  suffix = ('+' + base.split('+', 1)[1]) if '+' in base else ''
  current_branch = base.split('+')[0].split('.')[0] + suffix
  branch = [current_branch]
  profile = [
    p for p in (common_profile + release_old_profile)
    if not any(
      p == x['profile'] and current_branch == x['branch']
      for x in exclude_profile_branch)]
  exclude_profile_branch = []
  release = True
  prerelease = not current_branch.isdigit() or int(current_branch) >= 17
else:
  branch = all_branch
  profile = common_profile + all_old_profile + beyond_profile
  release = False
  prerelease = True

print(f'branch={json.dumps(branch)}')
print(f'profile={json.dumps(profile)}')
print(f'exclude_profile_branch={json.dumps(exclude_profile_branch)}')
print(f'alt_branch={json.dumps(alt_branch)}')
print(f'alt_profile={json.dumps(alt_profile)}')
print(f'alt_osrel={json.dumps(alt_osrel)}')
print(f'release={json.dumps(release)}')
print(f'prerelease={json.dumps(prerelease)}')
print(f'sat_group={json.dumps(sat_group_repr)}')
