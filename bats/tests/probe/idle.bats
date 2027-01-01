load '../helpers/load'

@test 'leave the runner idle, then start the VM' {
    for i in {0..11}; do
        host_probe "idle-at-$((i * 5))min"
        sleep 300
    done
    top_probe idle-end
    for i in 1 2 3; do
        timed_boot "after-idle-$i"
    done
}
