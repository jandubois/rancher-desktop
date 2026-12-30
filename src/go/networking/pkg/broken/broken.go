// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: SUSE LLC
// SPDX-FileCopyrightText: The Rancher Desktop Authors

// Package broken breaks features on purpose, to check that their tests fail.
package broken

import (
	"os"
	"slices"
	"strings"
)

// Is tells whether RD_BREAK has the name of the break. Spaces separate the names.
func Is(name string) bool {
	return slices.Contains(strings.Fields(os.Getenv("RD_BREAK")), name)
}
