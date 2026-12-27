package libuci_test

import (
	"bytes"
	"context"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"mime/multipart"
	"net"
	"net/http"
	"net/textproto"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"testing"
	"time"

	"github.com/c64uploader/go-ultimate"
)

const (
	addrSignal = 0xD7FF // test writes 1 on completion
	addrInput  = 0xC008 // host->C64 input (8 bytes for echo server info)

	prgUploadName = "ucitest.prg"
)

func newClient() (*ultimate.Client, error) {
	addr := getDeviceAddress()
	var opts []ultimate.Option
	if pw := os.Getenv("C64U_PASSWORD"); pw != "" {
		opts = append(opts, ultimate.WithPassword(pw))
	}
	return ultimate.New(addr, opts...)
}

func setupCtx(t *testing.T) context.Context {
	ctx, cancel := context.WithTimeout(context.Background(), 30*time.Second)
	t.Cleanup(cancel)
	return ctx
}

func getDeviceAddress() string {
	if addr := os.Getenv("C64U_ADDRESS"); addr != "" {
		return addr
	}
	return "c64u"
}

// BuildAll runs 'make' in the repo root to compile all C tests into .prg files.
func BuildAll() error {
	args := []string{"-j", "-C", "../..", "build-tests"}
	if cc := os.Getenv("CC"); cc != "" {
		args = append(args, "CC="+cc)
	}
	cmd := exec.Command("make", args...)
	cmd.Stdout = os.Stdout
	cmd.Stderr = os.Stderr
	return cmd.Run()
}

func compilerID() string {
	cc := os.Getenv("CC")
	if strings.Contains(strings.ToLower(filepath.Base(cc)), "oscar") {
		return "oscar64"
	}
	return "cc65"
}

// RunTest uploads a PRG, sends optional input, waits for completion, and returns the result.
func RunTest(ctx context.Context, t *testing.T, client *ultimate.Client, prgPath string, inputData []byte) (passed bool, screen string, err error) {
	t.Helper()

	// Reboot C64 and wait for READY
	t.Log("rebooting C64...")
	if err := client.Machine.Reset(ctx); err != nil {
		return false, "", fmt.Errorf("reset machine: %w", err)
	}

	t.Log("waiting for READY...")
	time.Sleep(2 * time.Second)
	t.Log("C64 ready")

	prg, err := os.ReadFile(prgPath)
	if err != nil {
		return false, "", fmt.Errorf("read PRG: %w", err)
	}

	// Clear signal and write host input
	if err := client.Machine.Poke(ctx, addrSignal, 0x00); err != nil {
		return false, "", fmt.Errorf("clear signal: %w", err)
	}
	if len(inputData) > 0 {
		if err := client.Machine.WriteMemory(ctx, addrInput, inputData); err != nil {
			return false, "", fmt.Errorf("write input: %w", err)
		}
	}

	t.Logf("running %s", prgPath)
	if err := runPRG(ctx, prg); err != nil {
		return false, "", fmt.Errorf("run PRG: %w", err)
	}

	// Wait for the test to signal completion at $D7FF.
	if _, err := waitForSignal(ctx, t, client); err != nil {
		return false, "", err
	}

	// Read screen and check for PASS
	scr, err := client.Debug.Screen(ctx)
	if err != nil {
		return false, "", fmt.Errorf("read screen: %w", err)
	}
	screen = strings.Join(scr.Rows, "\n")
	passed = strings.Contains(screen, "PASS")
	return passed, screen, nil
}

// runPRG uploads and starts a program. The device stores an upload without a
// name as a new file in /Temp and never deletes it, which fills the RAM disk.
// A named upload replaces the previous one.
func runPRG(ctx context.Context, prg []byte) error {
	var body bytes.Buffer
	form := multipart.NewWriter(&body)
	file, err := form.CreateFormFile("file", prgUploadName)
	if err != nil {
		return err
	}
	if _, err := file.Write(prg); err != nil {
		return err
	}
	if err := form.Close(); err != nil {
		return err
	}
	resp, err := deviceRequest(ctx, http.MethodPost, "/v1/runners:run_prg", form.FormDataContentType(), &body)
	if err != nil {
		return err
	}
	defer resp.Body.Close()
	if resp.StatusCode != http.StatusOK {
		msg, _ := io.ReadAll(resp.Body)
		return fmt.Errorf("HTTP %d: %s", resp.StatusCode, msg)
	}
	return nil
}

func waitForSignal(ctx context.Context, t *testing.T, client *ultimate.Client) (byte, error) {
	t.Helper()
	for {
		data, err := client.Machine.ReadMemory(ctx, addrSignal, 1)
		if err != nil {
			return 0, fmt.Errorf("read signal: %w", err)
		}
		if len(data) > 0 && data[0] != 0 {
			t.Logf("signal: 0x%02X", data[0])
			return data[0], nil
		}
		select {
		case <-ctx.Done():
			return 0, fmt.Errorf("signal timeout: %w", ctx.Err())
		case <-time.After(500 * time.Millisecond):
		}
	}
}

// helpers

func deleteDeviceFile(path string) error { return ftpDelete("DELE", path) }

func deleteDeviceDir(path string) error { return ftpDelete("RMD", path) }

func createDeviceDir(path string) error { return ftpCommand(257, "MKD", path) }

// ftpDelete ignores a missing file or directory.
func ftpDelete(command, path string) error {
	err := ftpCommand(250, command, path)
	if err == nil {
		return nil
	}
	ctx, cancel := context.WithTimeout(context.Background(), 5*time.Second)
	defer cancel()
	_, infoErr := testClient.Files.Info(ctx, path)
	var apiErr *ultimate.APIError
	if errors.As(infoErr, &apiErr) && apiErr.StatusCode == http.StatusNotFound {
		return nil
	}
	return err
}

// ftpCommand logs in and runs one command that takes a path.
func ftpCommand(code int, command, path string) error {
	conn, err := net.DialTimeout("tcp", net.JoinHostPort(getDeviceAddress(), "21"), 5*time.Second)
	if err != nil {
		return fmt.Errorf("connect FTP: %w", err)
	}
	ftp := textproto.NewConn(conn)
	defer ftp.Close()
	if err := conn.SetDeadline(time.Now().Add(10 * time.Second)); err != nil {
		return fmt.Errorf("set FTP deadline: %w", err)
	}

	if _, _, err := ftp.ReadResponse(220); err != nil {
		return fmt.Errorf("read FTP greeting: %w", err)
	}
	if err := ftp.PrintfLine("USER anonymous"); err != nil {
		return fmt.Errorf("send FTP user: %w", err)
	}
	if _, _, err := ftp.ReadResponse(331); err != nil {
		return fmt.Errorf("FTP user: %w", err)
	}
	password := os.Getenv("C64U_PASSWORD")
	if password == "" {
		password = "guest"
	}
	if err := ftp.PrintfLine("PASS %s", password); err != nil {
		return fmt.Errorf("send FTP password: %w", err)
	}
	if _, _, err := ftp.ReadResponse(230); err != nil {
		return fmt.Errorf("FTP login: %w", err)
	}
	if err := ftp.PrintfLine("%s %s", command, path); err != nil {
		return fmt.Errorf("send FTP %s: %w", command, err)
	}
	if _, _, err := ftp.ReadResponse(code); err != nil {
		return fmt.Errorf("FTP %s %s: %w", command, path, err)
	}
	return nil
}

// deviceRequest sends a REST request that go-ultimate has no function for.
func deviceRequest(ctx context.Context, method, path, contentType string, body io.Reader) (*http.Response, error) {
	req, err := http.NewRequestWithContext(ctx, method, "http://"+getDeviceAddress()+path, body)
	if err != nil {
		return nil, err
	}
	if contentType != "" {
		req.Header.Set("Content-Type", contentType)
	}
	if pw := os.Getenv("C64U_PASSWORD"); pw != "" {
		req.Header.Set("X-Password", pw)
	}
	return http.DefaultClient.Do(req)
}

// go-ultimate expects "softiec", while firmware 1.1.0 names this entry "IEC Drive".
func softIECPath(ctx context.Context) (string, error) {
	resp, err := deviceRequest(ctx, http.MethodGet, "/v1/drives", "", nil)
	if err != nil {
		return "", err
	}
	defer resp.Body.Close()
	if resp.StatusCode != http.StatusOK {
		return "", fmt.Errorf("read drives: HTTP %d", resp.StatusCode)
	}

	var result struct {
		Drives []struct {
			IEC *struct {
				Enabled    bool `json:"enabled"`
				Partitions []struct {
					Path string `json:"path"`
				} `json:"partitions"`
			} `json:"IEC Drive"`
		} `json:"drives"`
	}
	if err := json.NewDecoder(resp.Body).Decode(&result); err != nil {
		return "", fmt.Errorf("decode drives: %w", err)
	}
	for _, drive := range result.Drives {
		iec := drive.IEC
		if iec == nil {
			continue
		}
		if !iec.Enabled {
			return "", nil
		}
		if len(iec.Partitions) == 0 || iec.Partitions[0].Path == "" {
			return "", fmt.Errorf("IEC Drive has no partition path")
		}
		return iec.Partitions[0].Path, nil
	}
	return "", nil
}

func parseIP(s string) []byte {
	var p [4]int
	if n, _ := fmt.Sscanf(s, "%d.%d.%d.%d", &p[0], &p[1], &p[2], &p[3]); n != 4 {
		return nil
	}
	for i := 0; i < 4; i++ {
		if p[i] < 0 || p[i] > 255 {
			return nil
		}
	}
	return []byte{byte(p[0]), byte(p[1]), byte(p[2]), byte(p[3])}
}
