//
//  Vietnamese.h
//  Vikey (based on OpenKey)
//
//  Created by Tuyen on 1/19/19.
//  Copyright © 2019 Tuyen Mai. All rights reserved.
//
// Modified for HKey by nghoang1288, 2026-11-01 - 2026-12-07:
//   - Expose shared Vietnamese table types for Windows app UI/tests.
//

#ifndef Vietnamese_h
#define Vietnamese_h
#include "DataType.h"
#include <vector>
#include <map>

extern std::map<Uint16, std::vector<std::vector<Uint16>>> _vowel;
extern std::map<Uint16, std::vector<std::vector<Uint32>>> _vowelCombine;
extern std::map<Uint16, std::vector<std::vector<Uint16>>> _vowelForMark;
extern std::vector<std::vector<Uint16>> _consonantD;
extern std::vector<std::vector<Uint16>> _consonantTable;
extern std::vector<std::vector<Uint16>> _endConsonantTable;
extern std::vector<Uint16> _standaloneWbad;
extern std::vector<std::vector<Uint16>> _doubleWAllowed;

extern std::map<Uint32, std::vector<Uint16>> _unicodeTable;

extern std::map<Uint32, Uint32> _characterMap;

extern Uint16 keyCodeToCharacter(const Uint32& keyCode);
#endif /* Vietnamese_h */
