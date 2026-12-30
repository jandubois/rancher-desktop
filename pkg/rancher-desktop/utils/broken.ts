// In window code, webpack replaces the global process.env with a constant that
// doesn't have RD_BREAK.
import { env } from 'process';

/**
 * Tells whether a feature should be broken on purpose, to check that its test
 * fails.  RD_BREAK has the names of the breaks, separated by spaces.
 */
export function isBroken(name: string): boolean {
  return (env.RD_BREAK ?? '').split(' ').includes(name);
}
