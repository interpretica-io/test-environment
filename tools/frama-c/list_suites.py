#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (C) 2026 Interpretica. All rights reserved.
"""
Print "<name>:<directory>" for test suites of a Tester configuration file.

Arguments are the file, which may be empty, and "<name>:<directory>" from
--tester-suite, which are used instead of what the file says.
"""

import os
import re
import sys
import xml.etree.ElementTree as ET


def expand(value):
    """Replace ${NAME} and ${NAME:-default} as Tester does."""
    return re.sub(r'\$\{(\w+)(?::-([^}]*))?\}',
                  lambda m: os.environ.get(m[1]) or m[2] or '', value)


def main():
    """Print the suites."""
    suites = {}
    if sys.argv[1]:
        for suite in ET.parse(sys.argv[1]).getroot().iter('suite'):
            src = suite.get('src')
            if src:
                suites[suite.get('name')] = expand(src)
    for suite in sys.argv[2:]:
        name, _, path = suite.partition(':')
        suites[name] = path

    for name, path in suites.items():
        print(f'{name}:{path}')


if __name__ == '__main__':
    main()
