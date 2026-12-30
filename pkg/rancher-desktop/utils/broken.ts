/**
 * Tells whether a feature should be broken on purpose, to check that its test
 * fails.  RD_BREAK has the names of the breaks, separated by spaces.
 */
export function isBroken(name: string): boolean {
  return (process.env.RD_BREAK ?? '').split(' ').includes(name);
}
