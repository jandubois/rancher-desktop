load '../helpers/load'

@test 'run a VM without an operating system, before any other VM' {
    local n
    for n in 1 2 3; do
        deep_probe "alone-$n"
    done
}
