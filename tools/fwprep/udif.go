// SPDX-License-Identifier: GPL-3.0-or-later

package main

// A reader for UDIF disk images (.dmg), the form the System volume takes in older IPSWs
// (e.g. iOS 15 / iPhone 13), where it is a UDIF container of compressed chunks wrapping a
// GPT disk, rather than a plain APFS image or an AEA archive. iOS 27's System image is a bare
// APFS container inside an AEA archive; the iOS 15 dmg instead holds a whole partitioned disk
// (protective MBR, GPT, then the Apple_APFS partition) with its sectors stored as raw,
// zero-fill, zlib, bzip2 or LZFSE chunks.
//
// The heavy lifting (koly trailer, plist block maps, chunk decompression, and the partition
// table) is done by go-apfs's dmg package, which is already a dependency: each dmg.Partition
// is an io.ReaderAt over that partition's decompressed sectors starting at offset 0, exactly
// what apfs.OpenReader wants. We only recognise the container and pick the APFS partition.

import (
	"fmt"
	"io"

	dmg "github.com/blacktop/go-apfs/pkg/disk/dmg"
)

const (
	kolyMagic    = "koly"     // the 4-byte UDIF trailer signature, at the very end of the file
	udifTrailer  = 512        // the trailer's size
	apfsSector   = 512        // UDIF/GPT logical sector size
	apfsNXMagic  = "NXSB"     // nx_superblock magic, at offset 0x20 of the container's first block
	nxMagicOff   = 0x20       // byte offset of nx_magic within an APFS object block
	nxProbeBytes = nxMagicOff + 4
)

// openUDIF returns a reader over the Apple_APFS partition of a UDIF dmg, with that partition's
// size, so apfs.OpenReader can read it the way it reads an AEA-decrypted bare container. ok is
// false, with no error, when source is not a UDIF dmg (so the caller leaves a plain APFS image
// untouched); a non-nil error means it is a dmg but could not be opened.
func openUDIF(source io.ReaderAt, size int64) (r io.ReaderAt, partSize int64, ok bool, err error) {
	if size < udifTrailer {
		return nil, 0, false, nil
	}
	sig := make([]byte, 4)
	if _, err := source.ReadAt(sig, size-udifTrailer); err != nil || string(sig) != kolyMagic {
		return nil, 0, false, nil // no koly trailer: not a UDIF dmg we handle
	}

	d, err := dmg.NewDMG(io.NewSectionReader(source, 0, size))
	if err != nil {
		return nil, 0, false, fmt.Errorf("UDIF: %w", err)
	}

	// Pick the partition whose first block is an APFS container (nx_superblock magic). This
	// matches dmg.Load()'s own choice without relying on its unexported partition index.
	for i := range d.Partitions {
		p := &d.Partitions[i]
		psize := int64(p.SectorCount) * apfsSector
		if psize < nxProbeBytes {
			continue
		}
		probe := make([]byte, nxProbeBytes)
		if _, err := p.ReadAt(probe, 0); err != nil {
			continue
		}
		if string(probe[nxMagicOff:nxMagicOff+4]) == apfsNXMagic {
			return p, psize, true, nil
		}
	}
	return nil, 0, false, fmt.Errorf("UDIF: no APFS partition found in dmg")
}
