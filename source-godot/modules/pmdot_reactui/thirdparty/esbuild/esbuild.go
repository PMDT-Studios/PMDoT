
package main

/*
#include <stdbool.h>
*/
import "C"

import (
	"fmt"

	"github.com/evanw/esbuild/pkg/api"
)

//export BuildBundle
func BuildBundle(entryPoint *C.char, outFile *C.char, write C.bool) C.bool{
	goEntry := C.GoString(entryPoint)
	goOut := C.GoString(outFile)

	result := api.Build(api.BuildOptions{
		EntryPoints: []string{goEntry},
		Bundle: true,
		MinifyWhitespace: true,
		MinifyIdentifiers: true,
		MinifySyntax: true,
		Outfile: goOut,
		Write: bool(write),
	})

	if len(result.Errors) > 0{
		for _, err := range result.Errors{
			fmt.Printf("Error compiling .tsx to .js files '%s': '%s'\n", goEntry, err.Text)
		}
		return C.bool(false)
	}

	return C.bool(true)
}

func main() {} //Dont used in go to c