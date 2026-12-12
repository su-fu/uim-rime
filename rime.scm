;;; rime.scm: uim glue for librime (libuim-rime.so)
;;; Copyright (c) 2026 su-fu
;;; SPDX-License-Identifier: MIT

(require "util.scm")
(require-custom "generic-key-custom.scm")

;; schema to use (Simplified Chinese pinyin)
(define rime-schema
  (if (symbol-bound? 'rime-schema) rime-schema "luna_pinyin_simp"))
;; start with input on when the IM is selected
(define rime-start-on?
  (if (symbol-bound? 'rime-start-on?) rime-start-on? #t))

(define rime-lib-initialized? #f)

;;; widgets / actions

(define rime-widgets '(widget_rime_input_mode))
(define default-widget_rime_input_mode 'action_rime_on)
(define rime-input-mode-actions '(action_rime_off action_rime_on))

(register-action 'action_rime_off
                 (lambda (rc) (list 'off "英" "English" "Direct input"))
                 (lambda (rc) (not (rime-context-on rc)))
                 (lambda (rc) (rime-set-on! rc #f)))

(register-action 'action_rime_on
                 (lambda (rc) (list 'on "中" "中文" "Rime pinyin"))
                 (lambda (rc) (rime-context-on rc))
                 (lambda (rc) (rime-set-on! rc #t)))

(define rime-configure-widgets
  (lambda ()
    (register-widget 'widget_rime_input_mode
                     (activity-indicator-new rime-input-mode-actions)
                     (actions-new rime-input-mode-actions))))

;;; context

(define rime-context-rec-spec
  (append
   context-rec-spec
   '((sid #f)
     (on #f)
     (cands ())
     (cand-active #f))))

(define-record 'rime-context rime-context-rec-spec)
(define rime-context-new-internal rime-context-new)

(define rime-context-new
  (lambda (id im)
    (let ((rc (rime-context-new-internal id im)))
      (if (not rime-lib-initialized?)
          (set! rime-lib-initialized? (rime-lib-init)))
      (if rime-lib-initialized?
          (let ((sid (rime-lib-create-session)))
            (rime-context-set-sid! rc sid)
            (if (and sid rime-schema)
                (rime-lib-select-schema sid rime-schema))))
      (rime-context-set-on! rc rime-start-on?)
      (rime-context-set-widgets! rc rime-widgets)
      rc)))

;;; key translation: uim key -> X11 keysym, uim modifiers -> rime mask

(define rime-keysym-alist
  '((backspace . #xff08) (tab . #xff09) (return . #xff0d) (escape . #xff1b)
    (delete . #xffff) (home . #xff50) (left . #xff51) (up . #xff52)
    (right . #xff53) (down . #xff54) (prior . #xff55) (next . #xff56)
    (end . #xff57) (insert . #xff63)
    (F1 . #xffbe) (F2 . #xffbf) (F3 . #xffc0) (F4 . #xffc1)))

(define rime-keysym
  (lambda (key)
    (cond
     ((integer? key) key)
     ((symbol? key)
      (let ((p (assq key rime-keysym-alist)))
        (and p (cdr p))))
     (else #f))))

(define rime-mask
  (lambda (state)
    (+ (if (shift-key-mask state) 1 0)
       (if (control-key-mask state) 4 0)
       (if (or (alt-key-mask state) (meta-key-mask state)) 8 0))))

;;; display

(define rime-update
  (lambda (rc)
    (let* ((sid (rime-context-sid rc))
           (commit (rime-lib-get-commit sid))
           (ctx (rime-lib-get-context sid)))
      (if commit
          (im-commit rc commit))
      (im-clear-preedit rc)
      (if ctx
          (for-each (lambda (seg)
                      (im-pushback-preedit rc (car seg) (cdr seg)))
                    (car ctx)))
      (im-update-preedit rc)
      (let ((cands (if ctx (cadr ctx) '())))
        (if (null? cands)
            (begin
              (if (rime-context-cand-active rc)
                  (im-deactivate-candidate-selector rc))
              (rime-context-set-cand-active! rc #f)
              (rime-context-set-cands! rc '()))
            (begin
              (if (or (not (rime-context-cand-active rc))
                      (not (equal? cands (rime-context-cands rc))))
                  (begin
                    (if (rime-context-cand-active rc)
                        (im-deactivate-candidate-selector rc))
                    (rime-context-set-cands! rc cands)
                    (im-activate-candidate-selector rc (length cands)
                                                    (length cands))
                    (rime-context-set-cand-active! rc #t)))
              (im-select-candidate rc (list-ref ctx 2))))))))

(define rime-flush
  (lambda (rc)
    (let ((sid (rime-context-sid rc)))
      (if sid
          (begin
            (rime-lib-commit-composition sid)
            (rime-update rc))))))

(define rime-set-on!
  (lambda (rc on)
    (if (not on)
        (rime-flush rc))
    (rime-context-set-on! rc on)))

;;; handlers

(define rime-init-handler
  (lambda (id im arg)
    (rime-context-new id im)))

(define rime-release-handler
  (lambda (rc)
    (let ((sid (rime-context-sid rc)))
      (if sid
          (rime-lib-destroy-session sid)))))

(define rime-press-key-handler
  (lambda (rc key key-state)
    (let ((sid (rime-context-sid rc)))
      (cond
       ((not (rime-context-on rc))
        (if (generic-on-key? key key-state)
            (rime-set-on! rc #t)
            (im-commit-raw rc)))
       ((generic-off-key? key key-state)
        (rime-set-on! rc #f))
       ((not sid)
        (im-commit-raw rc))
       (else
        (let ((ks (rime-keysym key)))
          (if (and ks (rime-lib-process-key sid ks (rime-mask key-state)))
              (rime-update rc)
              (begin
                (rime-update rc)
                (im-commit-raw rc)))))))))

(define rime-release-key-handler
  (lambda (rc key key-state)
    (if (not (rime-context-on rc))
        (im-commit-raw rc))))

(define rime-reset-handler
  (lambda (rc)
    (let ((sid (rime-context-sid rc)))
      (if sid
          (begin
            (rime-lib-clear-composition sid)
            (rime-update rc))))))

(define rime-get-candidate-handler
  (lambda (rc idx accel-enum-hint)
    (let ((cands (rime-context-cands rc)))
      (list (if (< idx (length cands)) (list-ref cands idx) "")
            (number->string (remainder (+ idx 1) 10))
            ""))))

(define rime-set-candidate-index-handler
  (lambda (rc idx)
    (let ((sid (rime-context-sid rc)))
      (if sid
          (begin
            (rime-lib-select-candidate-on-page sid idx)
            (rime-update rc))))))

(define rime-focus-in-handler
  (lambda (rc) #f))

(define rime-focus-out-handler
  (lambda (rc) #f))

(register-im
 'rime
 "zh_CN"
 "UTF-8"
 (N_ "Rime")
 (N_ "Rime pinyin (Simplified Chinese)")
 #f
 rime-init-handler
 rime-release-handler
 context-mode-handler
 rime-press-key-handler
 rime-release-key-handler
 rime-reset-handler
 rime-get-candidate-handler
 rime-set-candidate-index-handler
 context-prop-activate-handler
 #f
 rime-focus-in-handler
 rime-focus-out-handler
 #f
 #f)

(rime-configure-widgets)
