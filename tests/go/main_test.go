package libuci_test

import (
	"context"
	"fmt"
	"os"
	"testing"

	"github.com/c64uploader/go-ultimate"
)

var (
	testClient *ultimate.Client
	prgDir     string
)

func TestMain(m *testing.M) {
	// Build C tests
	fmt.Println("building C tests...")
	if err := BuildAll(); err != nil {
		fmt.Fprintf(os.Stderr, "build failed: %v\n", err)
		os.Exit(1)
	}

	// Create client
	var err error
	testClient, err = newClient()
	if err != nil {
		fmt.Fprintf(os.Stderr, "client: %v\n", err)
		os.Exit(1)
	}

	// Connectivity check
	fmt.Printf("connecting to %s...\n", getDeviceAddress())
	v, err := testClient.Version(context.Background())
	if err != nil {
		fmt.Fprintf(os.Stderr, "cannot reach device: %v\n", err)
		os.Exit(1)
	}
	fmt.Printf("connected (API %s)\n", v.Version)

	prgDir = "../build/" + compilerID()

	code := m.Run()
	if err := deleteDeviceFile("/temp/" + prgUploadName); err != nil {
		fmt.Fprintf(os.Stderr, "clean up test program: %v\n", err)
	}
	os.Exit(code)
}
