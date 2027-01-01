load '../helpers/load'

@test 'start the VM over and over' {
    begin=$SECONDS
    n=0
    while ((SECONDS - begin < 75 * 60)); do
        n=$((n + 1))
        timed_boot "repeat-$n-at-$(((SECONDS - begin) / 60))min"
    done
    sleep 600
    timed_boot after-rest-1
    timed_boot after-rest-2
}
