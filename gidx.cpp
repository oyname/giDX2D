// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "gidx.h"

/*
	Die einzelnen Objekte der giDX² Engine. Sie werden in gidxwin.cpp
	angelegt und wieder freigegeben.
*/
std::unique_ptr<gdx::CGidxGraphic> pGraphic;
std::unique_ptr<gdx::CGidxInput>   pInput;
std::unique_ptr<gdx::CGidxSound>   pSound;
