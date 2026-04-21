# ngx_stream_access_control_module

# Name

A custom nginx stream module for advanced access control based on variables.

# Table of Content

- [ngx\_stream\_access\_control\_module](#ngx_stream_access_control_module)
- [Name](#name)
- [Table of Content](#table-of-content)
- [Status](#status)
- [Synopsis](#synopsis)
- [Installation](#installation)
- [Directives](#directives)
  - [access](#access)
  - [access\_inherit](#access_inherit)
- [Author](#author)
- [License](#license)

# Status

This Nginx module is currently considered experimental. Issues and PRs are welcome if you encounter any problems.

# Synopsis

```nginx
stream {
    map "" $var1 {
        default "";
    }

    map "" $var2 {
        default 1;
    }

    server {
        listen 1080;

        

        # Allow access if $var2 is non-empty and not zero. The allowed request will no longer match the remaining access control rules.
        # set $var1 1;
        access allow $var1;

        # Deny access if $var1 is non-empty and not zero
        access deny $var2;
    }
}
```

# Installation

To use theses modules, configure your nginx branch with `--add-module=/path/to/ngx_stream_access_control_module`.

# Directives

## access

**Syntax:** *access [allow|deny] variable;*

**Default:** *-*

**Context:** *stream, server*

The access directive defines an access control rule based on a variable. The variable is evaluated at runtime, and if it is non-empty and not zero, the rule is considered matched.

The `allow` parameter allows access if the condition is met. The allowed request will no longer match the remaining access control rules.
The `deny`  parameter denies access if the condition is met.

## access_inherit

**Syntax:** *access_inherit on | off | before | after;*

**Default:** *access_inherit on;*

**Context:** *stream, server*

Allows altering inheritance rules for the values specified in the `access` directive. By default, the standard inheritance model is used.

The `before` parameter specifies that the rules inherited from the previous configuration level will be applied before the rules specified in the current location block.

the `after` parameter specifies that the rules inherited from the previous configuration level will be applied after the rules specified in the current location block.

The `off` parameter cancels inheritance of the values from the previous configuration level.

# Author

Hanada im@hanada.info

# License

This Nginx module is licensed under [BSD 2-Clause License](LICENSE).
