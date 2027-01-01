// web (internal), a test's page: a file as a package that comes built has it, a script and no TypeScript, which loads through the context it is handed.

export const shelf = (cx) => cx.useData("shelf", async () => ["Kindred"]);
