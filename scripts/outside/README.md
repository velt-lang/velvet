# Packages from outside

With the framework toolchain selected, use `bash scripts/outside-test.sh --packages`.
Give it a new folder as a last argument to keep the registry, projects and logs.
The ordinary checkout trial runs separately. This trial needs the tools for native
publishing on the current host, a graphics device for the off-screen picture and
Perl with JSON::PP. It starts no registry server.

The script publishes copies of the Velvet dependencies to a fresh directory
registry, using the workspace version, leaving out development dependencies
and building native libraries just for this host. It then installs and publishes
three packages by version alone. No path into the checkout is available to the app.

* Check the page entry as TSX. This step does not run a browser.
* Check the server's HTML and the window's pixels. Both marks use the same
  five by five drawing. SVG and a general path reader belong to later steps.
* Check each file in `app/wrong` separately. Its one `// refused:` line is
  a regular expression for the error message. Every error must match it
  and name that file. A successful check, timeout or unrelated failure is red.
* Install again with only web entries and no permission for native libraries.
  If a dependency of the unused window entry prevents that, leave the failure
  visible. The log names the dependency that needs separating.
