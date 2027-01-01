// router: `DEV` in a page: false in a script that is released, whose bundler then leaves out what only a developer needs. ("#dev"; always.velt is every other
// target's.)

declare const __DEV__: boolean;
export const DEV = __DEV__;
