//go:build windows

// Command hvsockprobe measures how long Windows keeps a pending Hyper-V
// socket connect alive when the WSL2 guest has no listener on the port.
package main

import (
	"bufio"
	"context"
	"errors"
	"flag"
	"fmt"
	"net"
	"os"
	"sort"
	"strings"
	"time"

	"github.com/Microsoft/go-winio"
	"github.com/Microsoft/go-winio/pkg/guid"
	"golang.org/x/sys/windows"
	"golang.org/x/sys/windows/registry"
)

type result struct {
	conn    net.Conn
	err     error
	elapsed time.Duration
	pending bool
}

// dial connects to the port on the VM with context.Background, so only
// Windows can end the connect; it stops waiting after maxWait.
func dial(vmID guid.GUID, port uint32, maxWait time.Duration) result {
	addr := &winio.HvsockAddr{VMID: vmID, ServiceID: winio.VsockServiceID(port)}
	start := time.Now()
	done := make(chan result, 1)
	go func() {
		conn, err := winio.Dial(context.Background(), addr)
		r := result{err: err, elapsed: time.Since(start)}
		// On error winio.Dial returns a nil *HvsockConn, which would make
		// r.conn a non-nil net.Conn.
		if err == nil {
			r.conn = conn
		}
		done <- r
	}()
	select {
	case r := <-done:
		return r
	case <-time.After(maxWait):
		return result{elapsed: time.Since(start), pending: true}
	}
}

func describe(r result) string {
	if r.pending {
		return fmt.Sprintf("still pending after %v", r.elapsed.Round(time.Millisecond))
	}
	s := fmt.Sprintf("%v err=%v", r.elapsed.Round(time.Millisecond), r.err)
	var errno windows.Errno
	if errors.As(r.err, &errno) {
		s += fmt.Sprintf(" errno=%d (%s)", uint32(errno), errno.Error())
	}
	return s
}

func round(name string) {
	fmt.Printf("\n=== %s round at %s\n", name, time.Now().UTC().Format(time.RFC3339))
}

func main() {
	listenPort := flag.Uint("listen-port", 6000, "guest port with a listener")
	deadPort := flag.Uint("dead-port", 6001, "guest port with no listener")
	concurrent := flag.Int("concurrent", 20, "dials in the concurrent round")
	maxWait := flag.Duration("max-wait", 10*time.Minute, "how long to wait for a dial")
	flag.Parse()

	key, err := registry.OpenKey(registry.LOCAL_MACHINE,
		`SOFTWARE\Microsoft\Windows NT\CurrentVersion\HostComputeService\VolatileStore\ComputeSystem`,
		registry.ENUMERATE_SUB_KEYS)
	if err != nil {
		fmt.Println("open registry key:", err)
		os.Exit(1)
	}
	names, err := key.ReadSubKeyNames(-1)
	key.Close()
	if err != nil {
		fmt.Println("read subkeys:", err)
		os.Exit(1)
	}
	fmt.Println("compute systems:", names)

	round("control")
	var wslVM guid.GUID
	found := false
	for _, name := range names {
		vmID, err := guid.FromString(name)
		if err != nil {
			fmt.Printf("%s: not a GUID: %v\n", name, err)
			continue
		}
		r := dial(vmID, uint32(*listenPort), *maxWait)
		line := ""
		if r.conn != nil {
			r.conn.SetReadDeadline(time.Now().Add(10 * time.Second))
			line, _ = bufio.NewReader(r.conn).ReadString('\n')
			line = strings.TrimSpace(line)
			r.conn.Close()
		}
		fmt.Printf("%s: %s line=%q\n", name, describe(r), line)
		if line == "hello" && !found {
			wslVM, found = vmID, true
		}
	}
	if !found {
		fmt.Println("no compute system answered hello on the listen port; cannot find the WSL VM")
		os.Exit(1)
	}
	fmt.Println("WSL VM:", wslVM)

	round("single")
	r := dial(wslVM, uint32(*deadPort), *maxWait)
	if r.conn != nil {
		r.conn.Close()
	}
	fmt.Println("dial:", describe(r))

	round("concurrent")
	results := make([]result, *concurrent)
	done := make(chan int)
	for i := range results {
		go func() {
			results[i] = dial(wslVM, uint32(*deadPort), *maxWait)
			done <- i
		}()
	}
	for range results {
		<-done
	}
	var durations []time.Duration
	for i, r := range results {
		if r.conn != nil {
			r.conn.Close()
		}
		fmt.Printf("dial %2d: %s\n", i, describe(r))
		if !r.pending {
			durations = append(durations, r.elapsed)
		}
	}
	fmt.Printf("%d finished, %d pending\n", len(durations), len(results)-len(durations))
	if len(durations) > 0 {
		sort.Slice(durations, func(a, b int) bool { return durations[a] < durations[b] })
		fmt.Printf("min %v median %v max %v\n", durations[0], durations[len(durations)/2], durations[len(durations)-1])
	}
}
