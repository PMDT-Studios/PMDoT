
package main

/*
#include <stdbool.h>
#include <stdlib.h>
*/
import "C"

import (
	"fmt"
	"unsafe"
	"github.com/evanw/esbuild/pkg/api"
)

//export BuildBundleInDisc
func BuildBundleInDisc(entryPoint *C.char, outFile *C.char) C.bool{
	goEntry := C.GoString(entryPoint)
	goOut := C.GoString(outFile)

	result := api.Build(api.BuildOptions{
		Format:api.FormatIIFE,
		GlobalName:"__scene",
		JSX:api.JSXAutomatic,
		External:[]string{"pmdot", "react", "react/jsx-runtime"},
		EntryPoints:[]string{goEntry},
		Bundle: true,
		MinifyWhitespace: true,
		MinifyIdentifiers: true,
		MinifySyntax: true,
		Outfile: goOut,
		Write: true,
	})

	if len(result.Errors) > 0{
		for _, err := range result.Errors{
			fmt.Printf("Error compiling .tsx to .js files '%s': '%s'\n", goEntry, err.Text)
		}
		return C.bool(false)
	}

	return C.bool(true)
}


//export BuildBundleToMemory
func BuildBundleToMemory(entryPoint *C.char) *C.char {
	goEntry := C.GoString(entryPoint)

	result := api.Build(api.BuildOptions{
		Format:api.FormatIIFE,
		GlobalName:"__scene",
		JSX:api.JSXAutomatic,
		External:[]string{"pmdot", "react", "react/jsx-runtime"},
		EntryPoints:       []string{goEntry},
		Bundle:            true,
		MinifyWhitespace:  true,
		MinifyIdentifiers: true,
		MinifySyntax:      true,
		Outfile:           "bundle.js",
		Write:             false,
	})

	if len(result.Errors) > 0 {
		for _, err := range result.Errors {
			fmt.Printf("Error compiling '%s': %s\n", goEntry, err.Text)
		}
		return nil
	}

	if len(result.OutputFiles) == 0 {
		return nil
	}

	return C.CString(string(result.OutputFiles[0].Contents))
}

//export FreeString
func FreeString(s *C.char) {
	C.free(unsafe.Pointer(s))
}

func main() {} //Dont used in go to c